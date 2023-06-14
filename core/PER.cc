/******************************************************************************
 * Copyright (c) 2000-2023 Ericsson Telecom AB
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors:
 *   Baranyi, Botond – initial implementation
 *
 ******************************************************************************/
#include "PER.hh"
#include "Integer.hh"
#include "Encdec.hh"
#include <cstdlib>

const unsigned char FrontBitMask[9] = {
  0x00, 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF };

const unsigned char BackBitMask[9] = {
  0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF };

const unsigned char MiddleBitMask[8][9] = {
  { 0x00, 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF },
  { 0x00, 0x40, 0x60, 0x70, 0x78, 0x7C, 0x7E, 0x7F, 0x00 },
  { 0x00, 0x20, 0x30, 0x38, 0x3C, 0x3E, 0x3F, 0x00, 0x00 },
  { 0x00, 0x10, 0x18, 0x1C, 0x1E, 0x1F, 0x00, 0x00, 0x00 },
  { 0x00, 0x08, 0x0C, 0x0E, 0x0F, 0x00, 0x00, 0x00, 0x00 },
  { 0x00, 0x04, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00 },
  { 0x00, 0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
  { 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } };

void PER_encode_opentype(TTCN_Buffer& p_main_buf, TTCN_Buffer& p_ot_buf, int p_options)
{
  size_t bit_pos = p_ot_buf.get_pos_bit() % 8;
  if (bit_pos != 0 || p_ot_buf.get_len() == 0) {
    // make sure the buffer is not empty, and that it contains a multiple of 8 bits
    unsigned char zero_bits = 0x00;
    p_ot_buf.PER_put_bits(8 - bit_pos, &zero_bits);
  }
  INTEGER length(p_ot_buf.get_len());
  int pos = 0;
  int mul_16k;
  do {
    mul_16k = length.PER_encode_length(p_main_buf, p_options);
    int encoded_octets = mul_16k == 0 ? (int)length : (mul_16k * PER_16K);
    p_main_buf.PER_put_bits(encoded_octets * 8, p_ot_buf.get_data() + pos);
    if (mul_16k > 0) {
      length = length - encoded_octets;
      pos += encoded_octets;
    }
  }
  while (mul_16k > 0);
}

void PER_decode_opentype(TTCN_Buffer& p_main_buf, TTCN_Buffer& p_ot_buf, int p_options)
{
  INTEGER length;
  int mul_16k;
  do {
    mul_16k = length.PER_decode_length(p_main_buf, p_options);
    unsigned char* data = new unsigned char[length];
    p_main_buf.PER_get_bits(length * 8, data);
    p_ot_buf.PER_put_bits(length * 8, data);
    delete[] data;
  }
  while (mul_16k > 0);
}

void PER_skip_opentype(TTCN_Buffer& p_main_buf, int p_options)
{
  INTEGER length;
  int mul_16k;
  do {
    mul_16k = length.PER_decode_length(p_main_buf, p_options);
    p_main_buf.PER_skip_bits(length * 8);
  }
  while (mul_16k > 0);
}

////////////////////////////////////////////////////////////////////////////////

Per_SetOf_Buffers::Per_SetOf_Buffers(int p_nof_elements)
: nof_elements(p_nof_elements)
{
  if (nof_elements > 0) {
    elements = new TTCN_Buffer*[nof_elements];
    for (int i = 0; i < nof_elements; ++i) {
      elements[i] = new TTCN_Buffer;
    }
  }
  else {
    elements = NULL;
  }
}

Per_SetOf_Buffers::~Per_SetOf_Buffers()
{
  if (elements != NULL) {
    for (int i = 0; i < nof_elements; ++i) {
      delete elements[i];
    }
    delete[] elements;
  }
}

TTCN_Buffer& Per_SetOf_Buffers::operator[](int p_index)
{
  if (p_index < 0 || p_index >= nof_elements) {
    TTCN_error("Internal error: PER set-of sorter index out of bounds");
  }
  return *elements[p_index];
}

int Per_Compare_Buffer(const void* p_left, const void* p_right)
{
  // compare two buffers bit-by-bit (both containing PER encodings);
  // if they are not of the same size, then treat the shorter one as if
  // it had zeros after its end
  const TTCN_Buffer* left_buf = *(const TTCN_Buffer* const *)p_left;
  const TTCN_Buffer* right_buf = *(const TTCN_Buffer* const *)p_right;
  size_t left_len = left_buf->get_len();
  size_t right_len = right_buf->get_len();
  size_t min_len = (left_len < right_len) ? left_len : right_len;
  const unsigned char* left_data = left_buf->get_data();
  const unsigned char* right_data = right_buf->get_data();
  for (size_t i = 0; i < min_len; ++i) {
    if (left_data[i] != right_data[i]) {
      return (int)left_data[i] - (int)right_data[i];
    }
  }
  if (left_len > min_len) {
    for (size_t i = min_len; i < left_len; ++i) {
      if (left_data[i] != 0x00) {
        return 1;
      }
    }
  }
  if (right_len > min_len) {
    for (size_t i = min_len; i < right_len; ++i) {
      if (right_data[i] != 0x00) {
        return -1;
      }
    }
  }
  return 0;
}

void Per_SetOf_Buffers::sort()
{
  qsort(elements, nof_elements, sizeof(TTCN_Buffer*), Per_Compare_Buffer);
}

////////////////////////////////////////////////////////////////////////////////

Per_Integer_Constraint::Per_Integer_Constraint(boolean p_ext)
: Per_Constraint(p_ext), setting(PER_INT_UNCONSTRAINED), val_a(NULL), val_b(NULL)
{
}

Per_Integer_Constraint::Per_Integer_Constraint(PerIntSetting p_setting, INTEGER* p_a, boolean p_ext)
: Per_Constraint(p_ext), setting(p_setting), val_a(p_a), val_b(NULL)
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_MINUS_INFINITY:
  case PER_INT_RANGE_PLUS_INFINITY:
    break; // OK
  default:
    TTCN_error("Internal error: Invalid PER integer constraint type: %d", (int) setting);
  }
}

Per_Integer_Constraint::Per_Integer_Constraint(INTEGER* p_a, INTEGER* p_b, boolean p_ext)
: Per_Constraint(p_ext), setting(PER_INT_RANGE_FINITE), val_a(p_a), val_b(p_b)
{
}

Per_Integer_Constraint::~Per_Integer_Constraint()
{
  switch (setting) {
  case PER_INT_RANGE_FINITE:
    delete val_b;
    // fall through
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_MINUS_INFINITY:
  case PER_INT_RANGE_PLUS_INFINITY:
    delete val_a;
    break;
  default:
    break;
  }
}

INTEGER Per_Integer_Constraint::get_nof_values() const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
    return INTEGER(1);
  case PER_INT_RANGE_FINITE:
    return *val_b - *val_a + 1;
  default:
    return INTEGER(0);
  }
}

INTEGER Per_Integer_Constraint::get_lower_bound() const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_FINITE:
  case PER_INT_RANGE_PLUS_INFINITY:
    return *val_a;
  default:
    TTCN_error("Internal error: Lower bound requested for invalid PER integer "
      "constraint type: %d", (int) setting);
  }
}

INTEGER Per_Integer_Constraint::get_upper_bound() const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_MINUS_INFINITY:
    return *val_a;
  case PER_INT_RANGE_FINITE:
    return *val_b;
  default:
    TTCN_error("Internal error: Upper bound requested for invalid PER integer "
      "constraint type: %d", (int) setting);
  }
}

boolean Per_Integer_Constraint::has_lower_bound() const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_FINITE:
  case PER_INT_RANGE_PLUS_INFINITY:
    return TRUE;
  default:
    return FALSE;
  }
}

boolean Per_Integer_Constraint::has_upper_bound() const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
  case PER_INT_RANGE_FINITE:
  case PER_INT_RANGE_MINUS_INFINITY:
    return TRUE;
  default:
    return FALSE;
  }
}

boolean Per_Integer_Constraint::is_within_extension_root(const INTEGER& x) const
{
  switch (setting) {
  case PER_INT_SINGLE_VALUE:
    return x == *val_a;
  case PER_INT_RANGE_FINITE:
    return x >= *val_a && x <= *val_b;
  case PER_INT_RANGE_PLUS_INFINITY:
    return x >= *val_a;
  case PER_INT_RANGE_MINUS_INFINITY:
    return x <= *val_a;
  default:
    return TRUE;
  }
}

////////////////////////////////////////////////////////////////////////////////

Per_Seq_Set_Constraint::Per_Seq_Set_Constraint(int* p_field_order, int p_nof_ext_adds,
                                         int* p_ext_add_indexes, boolean p_ext)
: Per_Constraint(p_ext), field_order(p_field_order), nof_ext_adds(p_nof_ext_adds),
  ext_add_indexes(p_ext_add_indexes)
{
  if (p_field_order == NULL) {
    TTCN_error("Internal error: Missing field order for PER SEQUENCE/SET constraint");
  }
}

////////////////////////////////////////////////////////////////////////////////

static Per_Integer_Constraint INTEGER_per_cons_;
const ASN_PERdescriptor_t INTEGER_per_ = { &INTEGER_per_cons_ };

const ASN_PERdescriptor_t FLOAT_per_ = { NULL }; // todo
const ASN_PERdescriptor_t BOOLEAN_per_ = { NULL }; // todo
const ASN_PERdescriptor_t BITSTRING_per_ = { NULL }; // todo

static Per_Integer_Constraint default_size_per_cons_(Per_Integer_Constraint::PER_INT_RANGE_PLUS_INFINITY, new INTEGER(0), FALSE);
const ASN_PERdescriptor_t OCTETSTRING_per_ = { &default_size_per_cons_ };

const ASN_PERdescriptor_t GeneralString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t NumericString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t UTF8String_per_ = { NULL }; // todo
const ASN_PERdescriptor_t PrintableString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t UniversalString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t BMPString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t GraphicString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t IA5String_per_ = { NULL }; // todo
const ASN_PERdescriptor_t TeletexString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t VideotexString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t VisibleString_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ASN_NULL_per_ = { NULL }; // todo
const ASN_PERdescriptor_t OBJID_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ASN_ROID_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ASN_ANY_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ENUMERATED_per_ = { NULL }; // todo
const ASN_PERdescriptor_t EXTERNAL_per_ = { NULL }; // todo
const ASN_PERdescriptor_t EMBEDDED_PDV_per_ = { NULL }; // todo
const ASN_PERdescriptor_t CHARACTER_STRING_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ObjectDescriptor_per_ = { NULL }; // todo
const ASN_PERdescriptor_t ASN_GeneralizedTime_per_ = { NULL }; // todo
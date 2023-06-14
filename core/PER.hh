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
#ifndef _PER_HH
#define _PER_HH

#include "Types.h"
#include "RInt.hh"
#include "Error.hh"
#include "Vector.hh"

class INTEGER;
struct default_struct;
class TTCN_Buffer;

enum PER_OPTIONS {
  PER_ALIGNED = 0x1,
  PER_CANONICAL = 0x2
};

#define PER_OCTET 256
#define PER_16K 16384
#define PER_64K 65536

extern const unsigned char FrontBitMask[9];
extern const unsigned char BackBitMask[9];
extern const unsigned char MiddleBitMask[8][9];

extern void PER_encode_opentype(TTCN_Buffer& p_main_buf, TTCN_Buffer& p_ot_buf, int p_options);
extern void PER_decode_opentype(TTCN_Buffer& p_main_buf, TTCN_Buffer& p_ot_buf, int p_options);
extern void PER_skip_opentype(TTCN_Buffer& p_main_buf, int p_options);

////////////////////////////////////////////////////////////////////////////////

class Per_SetOf_Buffers {
  int nof_elements;
  TTCN_Buffer** elements;

  Per_SetOf_Buffers(const Per_SetOf_Buffers&); // copy disabled
  Per_SetOf_Buffers operator=(const Per_SetOf_Buffers&); // assignment disabled
public:
  Per_SetOf_Buffers(int p_nof_elements);
  ~Per_SetOf_Buffers();
  TTCN_Buffer& operator[](int p_index);
  void sort();
};

////////////////////////////////////////////////////////////////////////////////

class Per_Constraint {
  boolean extension_marker;
public:
  Per_Constraint(boolean p_ext = FALSE): extension_marker(p_ext) { }
  virtual ~Per_Constraint() { }
  boolean has_extension_marker() const { return extension_marker; }
};

////////////////////////////////////////////////////////////////////////////////

class Per_Integer_Constraint : public Per_Constraint {
public:
  enum PerIntSetting {
    PER_INT_UNCONSTRAINED, // (MIN..MAX)
    PER_INT_SINGLE_VALUE, // (a)
    PER_INT_RANGE_FINITE, // (a..b)
    PER_INT_RANGE_MINUS_INFINITY, // (MIN..a)
    PER_INT_RANGE_PLUS_INFINITY   // (a..MAX)
  };

private:
  PerIntSetting setting;
  INTEGER* val_a;
  INTEGER* val_b;

public:
  Per_Integer_Constraint(boolean p_ext = FALSE);
  Per_Integer_Constraint(PerIntSetting p_setting, INTEGER* p_a, boolean p_ext);
  Per_Integer_Constraint(INTEGER* p_a, INTEGER* p_b, boolean p_ext);
  ~Per_Integer_Constraint();

  INTEGER get_nof_values() const;
  INTEGER get_lower_bound() const;
  INTEGER get_upper_bound() const;
  boolean has_lower_bound() const;
  boolean has_upper_bound() const;
  boolean is_within_extension_root(const INTEGER& x) const;
};

////////////////////////////////////////////////////////////////////////////////

class Per_Seq_Set_Constraint : public Per_Constraint {
  int* field_order;
  int nof_ext_adds;
  int* ext_add_indexes;
public:
  Per_Seq_Set_Constraint(int* p_field_order, int p_nof_ext_adds, int* p_ext_add_indexes, boolean p_ext);
  const int* get_field_order() const { return field_order; }
  int get_nof_ext_adds() const { return nof_ext_adds; }
  const int* get_ext_add_indexes() const { return ext_add_indexes; }
};

////////////////////////////////////////////////////////////////////////////////

struct ASN_PERdescriptor_t {
  const Per_Constraint* c;
};

extern const ASN_PERdescriptor_t INTEGER_per_;
extern const ASN_PERdescriptor_t FLOAT_per_;
extern const ASN_PERdescriptor_t BOOLEAN_per_;
extern const ASN_PERdescriptor_t BITSTRING_per_;
extern const ASN_PERdescriptor_t OCTETSTRING_per_;
extern const ASN_PERdescriptor_t GeneralString_per_;
extern const ASN_PERdescriptor_t NumericString_per_;
extern const ASN_PERdescriptor_t UTF8String_per_;
extern const ASN_PERdescriptor_t PrintableString_per_;
extern const ASN_PERdescriptor_t UniversalString_per_;
extern const ASN_PERdescriptor_t BMPString_per_;
extern const ASN_PERdescriptor_t GraphicString_per_;
extern const ASN_PERdescriptor_t IA5String_per_;
extern const ASN_PERdescriptor_t TeletexString_per_;
extern const ASN_PERdescriptor_t VideotexString_per_;
extern const ASN_PERdescriptor_t VisibleString_per_;
extern const ASN_PERdescriptor_t ASN_NULL_per_;
extern const ASN_PERdescriptor_t OBJID_per_;
extern const ASN_PERdescriptor_t ASN_ROID_per_;
extern const ASN_PERdescriptor_t ASN_ANY_per_;
extern const ASN_PERdescriptor_t ENUMERATED_per_;
extern const ASN_PERdescriptor_t EXTERNAL_per_;
extern const ASN_PERdescriptor_t EMBEDDED_PDV_per_;
extern const ASN_PERdescriptor_t CHARACTER_STRING_per_;
extern const ASN_PERdescriptor_t ObjectDescriptor_per_;
extern const ASN_PERdescriptor_t ASN_GeneralizedTime_per_;

#endif // _PER_HH
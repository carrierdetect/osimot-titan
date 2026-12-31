/******************************************************************************
 * Copyright (c) 2000-2026 Ericsson Telecom AB
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors:
 *   Balasko, Jeno
 *   Cserveni, Akos
 *   Feher, Csaba
 *   Forstner, Matyas
 *   Raduly, Csaba
 *   Szabados, Kristof
 *   Szabo, Janos Zoltan – initial implementation
 *
 ******************************************************************************/
#include "Object.hh"
#include "../Identifier.hh"
#include "Block.hh"
#include "TokenBuf.hh"
#include "../Type.hh"
#include "../Value.hh"
#include "OCSV.hh"
#include "../main.hh"

namespace Asn {

  // =================================
  // ===== ObjectClass
  // =================================

  // =================================
  // ===== OC_defn
  // =================================

  OC_defn::OC_defn()
    : ObjectClass(), block_fs(0), block_ws(0), fss(0),
      ocs(0), is_erroneous(true), is_generated(false)
  {
  }

  OC_defn::OC_defn(Block *p_block_fs, Block *p_block_ws)
    : ObjectClass(), block_fs(p_block_fs), block_ws(p_block_ws), fss(0),
      ocs(0), is_erroneous(false), is_generated(false)
  {
    if(!p_block_fs)
      FATAL_ERROR("NULL parameter: Asn::OC_defn::OC_defn()");
  }

  OC_defn::OC_defn(const OC_defn& p)
    : ObjectClass(p), is_erroneous(p.is_erroneous),
      is_generated(false)
  {
    block_fs=p.block_fs?p.block_fs->clone():0;
    block_ws=p.block_ws?p.block_ws->clone():0;
    fss=p.fss?p.fss->clone():0;
    if(fss) fss->set_my_oc(this);
    /* warning: this is not implemented */
    // ocs=p.ocs?p.ocs->clone():0;
    ocs=0;
  }

  OC_defn::~OC_defn()
  {
    delete block_fs;
    delete block_ws;
    delete fss;
    delete ocs;
  }

  void OC_defn::set_fullname(const string& p_fullname)
  {
    ObjectClass::set_fullname(p_fullname);
    if(fss) fss->set_fullname(p_fullname);
  }

  void OC_defn::chk()
  {
    if(checked) return;
    checked=true;
    parse_block_fs();
    if(!ocs) {
      TokenBuf *t_tb=block_ws?block_ws->get_TokenBuf():0;
      ocs=new OCS_root();
      Error_Context ec(this, "In syntax of ObjectClass `%s'",
                       this->get_fullname().c_str());
      OCSV_Builder *ocsv_builder=new OCSV_Builder(t_tb, fss);
      ocs->accept(*ocsv_builder);
      delete ocsv_builder;
      delete block_ws; block_ws=0;
    }
    fss->chk();
  }

  void OC_defn::chk_this_obj(Object *p_obj)
  {
    if(!p_obj)
      FATAL_ERROR("NULL parameter: Asn::OC_defn::chk_this_obj()");
    if(is_erroneous) return;
    Obj_defn *obj=p_obj->get_refd_last();
    Error_Context ec(obj, "In object definition `%s'",
                     obj->get_fullname().c_str());
    for(size_t i=0; i<fss->get_nof_fss(); i++) {
      FieldSpec *fspec=fss->get_fs_byIndex(i)->get_last();
      if(!obj->has_fs_withName(fspec->get_id())) {
        if(!(fspec->get_is_optional() || fspec->has_default())
           && !(obj->get_is_erroneous())) {
          obj->error("Missing setting for `%s'",
                     fspec->get_id().get_dispname().c_str());
          obj->set_is_erroneous();
        }
        continue;
      }
      FieldSetting *fset=obj->get_fs_byName(fspec->get_id());
      if(!fset) continue;
      Error_Context ec2(fset, "In setting for `%s'",
                        fspec->get_id().get_dispname().c_str());
      fset->set_genname(obj->get_genname_own(), fspec->get_id().get_name());
      if(fspec->get_fstype()==FieldSpec::FS_V_VT) {
        /* X.681 9.9: the type of this value is whatever this object gives for
         * the governing field, so resolve that setting first -- the class may
         * declare the fields in either order -- and hand the type over.
         * FieldSetting::chk() is idempotent, so checking it here costs
         * nothing when the loop reaches it. */
        FieldSpec_V_VT *vt_fspec=dynamic_cast<FieldSpec_V_VT*>(fspec);
        FieldSetting_Value *vt_fset=dynamic_cast<FieldSetting_Value*>(fset);
        FieldSpec *gov_fspec=vt_fspec?vt_fspec->get_governor_fs():0;
        Type *gov=0;
        if(gov_fspec) {
          const Identifier& gov_id=gov_fspec->get_id();
          if(obj->has_fs_withName(gov_id)) {
            FieldSetting *gov_fset=obj->get_fs_byName(gov_id);
            if(gov_fset) {
              gov_fset->set_genname(obj->get_genname_own(),
                                    gov_id.get_name());
              gov_fset->chk(gov_fspec);
              gov=dynamic_cast<Type*>(gov_fset->get_setting());
            }
          }
          else if(gov_fspec->has_default())
            gov=dynamic_cast<Type*>(gov_fspec->get_default());
        }
        if(vt_fset) vt_fset->set_vt_governor(gov);
      }
      fset->chk(fspec);
    } // for i
  }

  void OC_defn::parse_block_fs()
  {
    if(fss) return;
    if(!block_fs) {
      if(!is_erroneous) FATAL_ERROR("Asn::OC_defn::parse_block_fs()");
    }
    else {
      Node *node=block_fs->parse(KW_Block_FieldSpecList);
      delete block_fs; block_fs=0;
      fss=dynamic_cast<FieldSpecs*>(node);
    }
    if(!fss) fss=new FieldSpecs();
    fss->set_fullname(get_fullname());
    fss->set_my_oc(this);
  }

  OCS_root* OC_defn::get_ocs()
  {
    chk();
    return ocs;
  }

  FieldSpecs* OC_defn::get_fss()
  {
    chk();
    return fss;
  }

  void OC_defn::generate_code(output_struct *target)
  {
    if(is_generated) return;
    is_generated=true;
    fss->generate_code(target);
  }

  void OC_defn::dump(unsigned level) const
  {
    DEBUG(level, "ObjectClass definition");
    if(block_fs)
      DEBUG(level, "with unparsed block");
    if(fss) {
      DEBUG(level, "with fieldspecs (%lu pcs):",
        static_cast<unsigned long>( fss->get_nof_fss()));
      fss->dump(level+1);
    }
    if(ocs) {
      DEBUG(level, "with syntax definition:");
      ocs->dump(level+1);
    }
  }

  // =================================
  // ===== OC_refd
  // =================================

  OC_refd::OC_refd(Reference *p_ref)
    : ObjectClass(), ref(p_ref), oc_error(0), oc_refd(0), oc_defn(0)
  {
    if(!p_ref)
      FATAL_ERROR("NULL parameter: Asn::OC_refd::OC_refd()");
  }

  OC_refd::OC_refd(const OC_refd& p)
    : ObjectClass(p), oc_error(0), oc_refd(0), oc_defn(0)
  {
    ref=p.ref->clone();
  }

  OC_refd::~OC_refd()
  {
    delete ref;
    delete oc_error;
  }

  void OC_refd::set_my_scope(Scope *p_scope)
  {
    ObjectClass::set_my_scope(p_scope);
    ref->set_my_scope(p_scope);
  }

  void OC_refd::set_fullname(const string& p_fullname)
  {
    ObjectClass::set_fullname(p_fullname);
    ref->set_fullname(p_fullname);
  }

  OC_defn* OC_refd::get_refd_last(ReferenceChain *refch)
  {
    if(!oc_defn) {
      bool destroy_refch=false;
      if(!refch) {
        refch=new ReferenceChain
          (ref, "While searching referenced ObjectClass");
        destroy_refch=true;
      }
      oc_defn=get_refd(refch)->get_refd_last(refch);
      if(destroy_refch) delete refch;
    }
    return oc_defn;
  }

  ObjectClass* OC_refd::get_refd(ReferenceChain *refch)
  {
    if(refch) refch->add(get_fullname());
    if(!oc_refd) {
      Setting *setting=0;
      Common::Assignment *ass=ref->get_refd_assignment();
      if(!ass) goto error;
      setting=ref->get_refd_setting();
      if(setting->get_st()==Setting::S_ERROR) goto error;
      oc_refd=dynamic_cast<ObjectClass*>(setting);
      if(!oc_refd) {
        error("This is not an objectclassreference: `%s'",
              ref->get_dispname().c_str());
        goto error;
      }
      goto end;
    error:
      oc_error=new OC_defn();
      oc_refd=oc_error;
    }
  end:
    return oc_refd;
  }

  void OC_refd::chk()
  {
    if(checked) return;
    checked=true;
    get_refd_last();
  }

  void OC_refd::chk_this_obj(Object *obj)
  {
    get_refd_last()->chk_this_obj(obj);
  }

  OCS_root* OC_refd::get_ocs()
  {
    chk();
    return get_refd_last()->get_ocs();
  }

  FieldSpecs* OC_refd::get_fss()
  {
    chk();
    return get_refd_last()->get_fss();
  }

  void OC_refd::generate_code(output_struct *target)
  {
    OC_defn *refd_last = get_refd_last();
    if(my_scope->get_scope_mod_gen() ==
       refd_last->get_my_scope()->get_scope_mod_gen())
      refd_last->generate_code(target);
  }

  void OC_refd::dump(unsigned level) const
  {
    DEBUG(level, "objectclassreference");
    level++;
    ref->dump(level);
  }

  // =================================
  // ===== FieldSpec
  // =================================

  FieldSpec::FieldSpec(fstype_t p_fstype, Identifier *p_id,
                       bool p_is_optional=false)
    : Node(), Location(), fstype(p_fstype), id(p_id),
      is_optional(p_is_optional), my_oc(0), checked(false)
  {
    if(!p_id)
      FATAL_ERROR("NULL parameter: Asn::FieldSpec::FieldSpec()");
  }

  FieldSpec::FieldSpec(const FieldSpec& p)
    : Node(p), Location(p), fstype(p.fstype), is_optional(p.is_optional),
      my_oc(0), checked(false)
  {
    id=p.id->clone();
  }

  FieldSpec::~FieldSpec()
  {
    delete id;
  }

  void FieldSpec::set_fullname(const string& p_fullname)
  {
    Node::set_fullname(p_fullname);
  }

  void FieldSpec::set_my_oc(OC_defn *p_oc)
  {
    my_oc=p_oc;
  }

  // =================================
  // ===== FieldSpec_Undef
  // =================================

  FieldSpec_Undef::FieldSpec_Undef(Identifier *p_id, Ref_defd *p_govref,
                                   bool p_is_optional, Node *p_defsetting)
    : FieldSpec(FS_UNDEF, p_id, p_is_optional),
      govref(p_govref), defsetting(p_defsetting), fs(0)
  {
    if(!p_govref)
      FATAL_ERROR("FieldSpec_Undef::FieldSpec_Undef()");
  }

  FieldSpec_Undef::FieldSpec_Undef(const FieldSpec_Undef& p)
    : FieldSpec(p)
  {
    govref=p.govref?p.govref->clone():0;
    defsetting=p.defsetting?p.defsetting->clone():0;
    fs=p.fs?p.fs->clone():0;
  }

  FieldSpec_Undef::~FieldSpec_Undef()
  {
    delete govref;
    delete defsetting;
    if(fs) delete fs;
  }

  /** \todo Enhance! (FS_VS_FT + refch!) */
  void FieldSpec_Undef::classify_fs(ReferenceChain *refch)
  {
    if(fstype!=FS_UNDEF) return;
    bool destroy_refch=false;
    if(!refch) {
      refch=new ReferenceChain(this, "While examining kind of fieldspec");
      destroy_refch=true;
    }
    else refch->mark_state();

    if(is_optional && defsetting) {
      error("OPTIONAL and DEFAULT are mutual exclusive");
      is_optional=false;
    }

    /* temporary pointers */
    Reference *t_ref=0;
    Reference *t_ref2=0;
    Block *t_block=0;

    if(!refch->add(get_fullname()))
      goto error;

    if((t_ref=dynamic_cast<Reference*>(govref))) {
      t_ref->set_my_scope(my_oc->get_my_scope());
      if(t_ref->refers_to_st(Setting::S_ERROR, refch))
        goto error;
    }
    if((t_ref=dynamic_cast<Reference*>(defsetting)))
      t_ref->set_my_scope(my_oc->get_my_scope());
    govref->set_fullname(get_fullname());
    if(defsetting) defsetting->set_fullname(get_fullname());

    if(id->isvalid_asn_objsetfieldref()
       && (t_ref=dynamic_cast<Ref_defd_simple*>(govref))
       && t_ref->refers_to_st(Setting::S_OC, refch)
       ) {
      ObjectSet *defobjset=0;
      if(defsetting) {
        if((t_block=dynamic_cast<Block*>(defsetting))) {
          defobjset=new OS_defn(t_block);
        }
        else {
          error("Cannot recognize DEFAULT setting"
                " for this ObjectSetFieldSpec");
          delete defobjset;
          defobjset=new OS_defn();
        }
      } // if defsetting
      fs=new FieldSpec_OS(id->clone(), new OC_refd(t_ref),
                          is_optional, defobjset);
      govref=0;
      defsetting=0;
      fstype=FS_OS;
    }
    else if(id->isvalid_asn_objfieldref()
            && (t_ref=dynamic_cast<Ref_defd_simple*>(govref))
            && t_ref->refers_to_st(Setting::S_OC, refch)
            ) {
      Object *defobj=0;
      if(defsetting) {
        if((t_block=dynamic_cast<Block*>(defsetting))) {
          defobj=new Obj_defn(t_block);
        }
        else if((t_ref2=dynamic_cast<Reference*>(defsetting))) {
          defobj=new Obj_refd(t_ref2);
        }
        else {
          error("Cannot recognize DEFAULT setting"
                " for this ObjectFieldSpec");
          delete defobj;
          defobj=new Obj_defn();
        }
      } // if defsetting
      fs=new FieldSpec_O(id->clone(), new OC_refd(t_ref),
                         is_optional, defobj);
      govref=0;
      defsetting=0;
      fstype=FS_O;
    }
    else if(id->isvalid_asn_valfieldref()
            && (t_ref=dynamic_cast<Ref_defd*>(govref))
            && (t_ref->refers_to_st(Setting::S_T, refch)
                || t_ref->refers_to_st(Setting::S_VS, refch))
            ) {
      Value *defval=0;
      if(defsetting) {
        if((t_block=dynamic_cast<Block*>(defsetting))) {
          defval=new Value(Value::V_UNDEF_BLOCK, t_block);
        }
        else if((t_ref2=dynamic_cast<Reference*>(defsetting))) {
          Ref_defd_simple *t_ref3=dynamic_cast<Ref_defd_simple*>(t_ref2);
          if(t_ref3 && !t_ref3->get_modid()) {
            defval=new Value(Value::V_UNDEF_LOWERID,
                             t_ref3->get_id()->clone());
            delete t_ref3;
          }
          else {
            defval=new Value(Value::V_REFD, t_ref2);
          }
        }
        else {
          error("Cannot recognize DEFAULT setting"
                " for this FixedTypeValueFieldSpec");
          delete defsetting;
          defval=new Value(Value::V_ERROR);
        }
      } // if defsetting
      fs=new FieldSpec_V_FT(id->clone(), new Type(Type::T_REFD, t_ref),
                            false, is_optional, defval);
      govref=0;
      defsetting=0;
      fstype=FS_V_FT;
    }
    else if(id->isvalid_asn_valsetfieldref()
            && (t_ref=dynamic_cast<Ref_defd*>(govref))
            && t_ref->refers_to_st(Setting::S_T, refch)
            ) {
      /* X.681 9.6 FixedTypeValueSetFieldSpec: `&Uppercase Type'.  The
       * identifier test is the same ampUPPER as an ObjectSetFieldSpec's, so
       * the two are told apart by the governor alone -- an object class above,
       * a type here.  That is why this arm must follow the S_OC one. */
      Block *defvalueset=0;
      if(defsetting) {
        if((t_block=dynamic_cast<Block*>(defsetting))) {
          defvalueset=t_block;
        }
        else {
          error("Cannot recognize DEFAULT setting"
                " for this FixedTypeValueSetFieldSpec");
          delete defsetting;
        }
      } // if defsetting
      fs=new FieldSpec_VS_FT(id->clone(), new Type(Type::T_REFD, t_ref),
                             is_optional, defvalueset);
      govref=0;
      defsetting=0;
      fstype=FS_VS_FT;
    }
    else {
      goto error;
    }
    goto end;
  error:
    fstype=FS_ERROR;
    error("Cannot recognize fieldspec");
    fs=new FieldSpec_Error(id->clone(), is_optional, defsetting!=0);
    delete defsetting; defsetting=0;
  end:
    fs->set_fullname(get_fullname());
    if(my_oc) fs->set_my_oc(my_oc);
    fs->set_location(*this);
    if(destroy_refch) delete refch;
    else refch->prev_state();
  }

  FieldSpec* FieldSpec_Undef::clone() const
  {
    if(fs) return fs->clone();
    else return new FieldSpec_Undef(*this);
  }

  void FieldSpec_Undef::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    if(fs) fs->set_fullname(p_fullname);
  }

  FieldSpec::fstype_t FieldSpec_Undef::get_fstype()
  {
    classify_fs();
    return fstype;
  }

  void FieldSpec_Undef::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    if(fs) fs->set_my_oc(p_oc);
  }

  bool FieldSpec_Undef::has_default()
  {
    if(fs) return fs->has_default();
    else return defsetting;
  }

  void FieldSpec_Undef::chk()
  {
    if(checked) return;
    classify_fs();
    fs->chk();
    checked=true;
  }

  Setting* FieldSpec_Undef::get_default()
  {
    classify_fs();
    return fs->get_default();
  }

  FieldSpec* FieldSpec_Undef::get_last()
  {
    classify_fs();
    return fs->get_last();
  }

  void FieldSpec_Undef::generate_code(output_struct *target)
  {
    classify_fs();
    fs->generate_code(target);
  }

  // =================================
  // ===== FieldSpec_Error
  // =================================

  FieldSpec_Error::FieldSpec_Error(Identifier *p_id, bool p_is_optional,
                                   bool p_has_default)
    : FieldSpec(FS_ERROR, p_id, p_is_optional), setting_error(0),
      has_default_flag(p_has_default)
  {
  }

  FieldSpec_Error::FieldSpec_Error(const FieldSpec_Error& p)
    : FieldSpec(p), setting_error(0), has_default_flag(p.has_default_flag)
  {
  }

  FieldSpec_Error::~FieldSpec_Error()
  {
    delete setting_error;
  }

  FieldSpec_Error *FieldSpec_Error::clone() const
  {
    return new FieldSpec_Error(*this);
  }

  bool FieldSpec_Error::has_default()
  {
    return has_default_flag;
  }

  Setting* FieldSpec_Error::get_default()
  {
    if(!setting_error && has_default_flag)
      setting_error=new Common::Setting_Error();
    return setting_error;
  }

  void FieldSpec_Error::chk()
  {

  }

  void FieldSpec_Error::generate_code(output_struct *)
  {

  }

  // =================================
  // ===== FieldSpec_T
  // =================================

  FieldSpec_T::FieldSpec_T(Identifier *p_id, bool p_is_optional,
                           Type *p_deftype)
    : FieldSpec(FS_T, p_id, p_is_optional), deftype(p_deftype)
  {
    if(is_optional && deftype) {
      error("OPTIONAL and DEFAULT are mutual exclusive");
      is_optional=false;
    }
    if (deftype) deftype->set_ownertype(Type::OT_TYPE_FLD, this);
  }

  FieldSpec_T::FieldSpec_T(const FieldSpec_T& p)
    : FieldSpec(p)
  {
    deftype=p.deftype?p.deftype->clone():0;
  }

  FieldSpec_T::~FieldSpec_T()
  {
    delete deftype;
  }

  void FieldSpec_T::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    if(deftype) deftype->set_fullname(p_fullname);
  }

  void FieldSpec_T::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    if(deftype) deftype->set_my_scope(my_oc->get_my_scope());
  }

  Type* FieldSpec_T::get_default()
  {
    return deftype;
  }

  void FieldSpec_T::chk()
  {
    if(checked) return;
    if(deftype) {
      deftype->set_genname(my_oc->get_genname_own(), id->get_name());
      deftype->chk();
    }
    checked=true;
  }

  void FieldSpec_T::generate_code(output_struct *target)
  {
    if (deftype) deftype->generate_code(target);
  }

  // =================================
  // ===== FieldSpec_V_FT
  // =================================

  FieldSpec_V_FT::FieldSpec_V_FT(Identifier *p_id, Type *p_fixtype,
                                 bool p_is_unique, bool p_is_optional,
                                 Value *p_defval)
    : FieldSpec(FS_V_FT, p_id, p_is_optional),
      fixtype(p_fixtype), is_unique(p_is_unique), defval(p_defval)
  {
    if(!p_fixtype)
      FATAL_ERROR("NULL parameter: FieldSpec_V_FT::FieldSpec_V_FT()");
    fixtype->set_ownertype(Type::OT_FT_V_FLD, this);
    if(is_optional && defval) {
      error("OPTIONAL and DEFAULT are mutual exclusive");
      is_optional=false;
    }
    if(is_unique && defval)
      error("UNIQUE and DEFAULT are mutual exclusive");
  }

  FieldSpec_V_FT::FieldSpec_V_FT(const FieldSpec_V_FT& p)
    : FieldSpec(p), is_unique(p.is_unique)
  {
    fixtype=p.fixtype->clone();
    defval=p.defval?p.defval->clone():0;
  }

  FieldSpec_V_FT::~FieldSpec_V_FT()
  {
    delete fixtype;
    delete defval;
  }

  void FieldSpec_V_FT::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    fixtype->set_fullname(p_fullname);
    if(defval) defval->set_fullname(p_fullname);
  }

  void FieldSpec_V_FT::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    Scope *scope=my_oc->get_my_scope();
    fixtype->set_my_scope(scope);
    if(defval) defval->set_my_scope(scope);
  }

  Value* FieldSpec_V_FT::get_default()
  {
    return defval;
  }

  void FieldSpec_V_FT::chk()
  {
    if(checked) return;
    fixtype->set_genname(my_oc->get_genname_own(), id->get_name());
    fixtype->chk();
    if(defval) {
      defval->set_my_governor(fixtype);
      fixtype->chk_this_value_ref(defval);
      fixtype->chk_this_value(defval, 0, Type::EXPECTED_CONSTANT,
        INCOMPLETE_NOT_ALLOWED, OMIT_NOT_ALLOWED, SUB_CHK);
      if (!semantic_check_only) {
        defval->set_genname_prefix("const_");
        defval->set_genname_recursive(string(fixtype->get_genname_own()) +
	  "_defval_");
	defval->set_code_section(GovernedSimple::CS_PRE_INIT);
      }
    }
    checked=true;
  }

  void FieldSpec_V_FT::generate_code(output_struct *target)
  {
    fixtype->generate_code(target);
    if(defval) {
      const_def cdef;
      Code::init_cdef(&cdef);
      fixtype->generate_code_object(&cdef, defval, NULL);
      cdef.init = defval->generate_code_init(cdef.init,
        defval->get_lhs_name().c_str());
      Code::merge_cdef(target, &cdef);
      Code::free_cdef(&cdef);
    }
  }

  // =================================
  // ===== FieldSpec_V_VT
  // =================================

  // =================================
  // ===== FieldSpec_VS_FT
  // =================================

  // =================================
  // ===== FieldSpec_VS_VT
  // =================================

  // =================================
  // ===== FieldSpec_VS_FT
  // =================================

  FieldSpec_VS_FT::FieldSpec_VS_FT(const FieldSpec_VS_FT& p)
    : FieldSpec(p)
  {
    fixtype=p.fixtype->clone();
    pristine=0;
    block_defvalueset=p.block_defvalueset?p.block_defvalueset->clone():0;
    defvalueset=0;
  }

  FieldSpec_VS_FT::FieldSpec_VS_FT(Identifier *p_id, Type *p_fixtype,
                                   bool p_is_optional,
                                   Block *p_block_defvalueset)
    : FieldSpec(FS_VS_FT, p_id, p_is_optional),
      fixtype(p_fixtype), pristine(0),
      block_defvalueset(p_block_defvalueset),
      defvalueset(0)
  {
    if(!p_fixtype)
      FATAL_ERROR("NULL parameter: FieldSpec_VS_FT::FieldSpec_VS_FT()");
    fixtype->set_ownertype(Type::OT_VSET_ASS, this);
  }

  FieldSpec_VS_FT::~FieldSpec_VS_FT()
  {
    delete fixtype;
    delete pristine;
    delete block_defvalueset;
    delete defvalueset;
  }

  void FieldSpec_VS_FT::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    fixtype->set_fullname(p_fullname);
  }

  void FieldSpec_VS_FT::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    fixtype->set_my_scope(my_oc->get_my_scope());
  }

  Setting* FieldSpec_VS_FT::get_default()
  {
    return defvalueset;
  }

  void FieldSpec_VS_FT::chk()
  {
    if(checked) return;
    checked=true;
    /* A copy taken BEFORE the governor is checked.  A setting needs a type it
     * can constrain and check; a copy taken afterwards carries
     * Setting::checked, so its chk() returns before the constraint is looked
     * at.  Where the governor is written as a reference FieldSetting_VS
     * rebuilds it from that reference, which is impossible when the governor
     * is a built-in type written out in the class, so keep one pristine
     * copy here. */
    pristine=fixtype->clone();
    fixtype->set_genname(my_oc->get_genname_own(), id->get_name());
    fixtype->chk();
    if(block_defvalueset) {
      /* A DEFAULT value set is the governing type carrying one more subtype
       * constraint, exactly as Ass_VS::chk() builds a ValueSet assignment. */
      Error_Context cntxt(this, "In DEFAULT value set of fieldspec `%s'",
                          id->get_dispname().c_str());
      defvalueset=fixtype->clone();
      defvalueset->set_my_scope(my_oc->get_my_scope());
      defvalueset->set_fullname(get_fullname()+".<default>");
      Node *node=block_defvalueset->parse(KW_Block_ValueSet);
      Constraint *vs_constr=dynamic_cast<Constraint*>(node);
      if(vs_constr) {
        if(!defvalueset->get_constraints())
          defvalueset->add_constraints(new Constraints());
        defvalueset->get_constraints()->add_con(vs_constr);
      }
      defvalueset->chk();
    }
  }

  void FieldSpec_VS_FT::generate_code(output_struct *)
  {
    /* Nothing.  X.681 9.6: a FixedTypeValueSetFieldSpec carries a set of
     * values of a type that is generated by its own assignment, and
     * contributes no encoding of its own.  Generating the governing type here
     * would emit the same spurious per-field descriptors that lower-casing
     * these fields produces: generated code for the ROSE modules was compared
     * with X.880's priority fields lower-cased and with them deleted outright,
     * and the wire codec is identical either way -- 0 differing lines in
     * Remote_Operations_Generic_ROS_PDUs and Remote_Operations_Useful_
     * Definitions, and in Remote_Operations_Information_Objects every
     * difference is a priority descriptor or pure reordering. */
  }

  // =================================
  // ===== FieldSpec_V_VT
  // =================================

  FieldSpec_V_VT::FieldSpec_V_VT(Identifier *p_id, FieldName *p_governor,
                                 bool p_is_optional, Block *p_block_defvalue)
    : FieldSpec(FS_V_VT, p_id, p_is_optional), governor(p_governor),
      block_defvalue(p_block_defvalue), governor_id(0)
  {
    if(!p_governor)
      FATAL_ERROR("NULL parameter: Asn::FieldSpec_V_VT::FieldSpec_V_VT()");
    if(governor->get_nof_fields()==1)
      governor_id=governor->get_field_byIndex(0);
  }

  FieldSpec_V_VT::FieldSpec_V_VT(const FieldSpec_V_VT& p)
    : FieldSpec(p), governor_id(0)
  {
    governor=p.governor->clone();
    block_defvalue=p.block_defvalue?p.block_defvalue->clone():0;
    if(governor->get_nof_fields()==1)
      governor_id=governor->get_field_byIndex(0);
  }

  FieldSpec_V_VT::~FieldSpec_V_VT()
  {
    delete governor;
    delete block_defvalue;
  }

  Setting* FieldSpec_V_VT::get_default()
  {
    /* chk() reports and drops any DEFAULT, so has_default() is false by the
     * time anything asks for one. */
    return 0;
  }

  FieldSpec* FieldSpec_V_VT::get_governor_fs()
  {
    if(!governor_id || !my_oc) return 0;
    FieldSpecs *fss=my_oc->get_fss();
    if(!fss || !fss->has_fs_withId(*governor_id)) return 0;
    FieldSpec *fs=fss->get_fs_byId(*governor_id)->get_last();
    if(!fs || fs->get_fstype()!=FS_T) return 0;
    return fs;
  }

  void FieldSpec_V_VT::chk()
  {
    if(checked) return;
    checked=true;
    if(block_defvalue) {
      /* X.681 9.9 allows DEFAULT here, but the value's type is whatever the
       * object gives for the governing field, so it cannot be checked once
       * for the class.  Nothing in the ITU corpus uses it. */
      error("Sorry, a DEFAULT value for a variable type value field is not"
            " supported");
      delete block_defvalue; block_defvalue=0;
    }
    if(!governor_id) {
      error("Sorry, a field name of more than one component (`%s') is not"
            " supported as the governor of a value field",
            governor->get_dispname().c_str());
      return;
    }
    FieldSpecs *fss=my_oc?my_oc->get_fss():0;
    if(!fss) return;
    if(!fss->has_fs_withId(*governor_id)) {
      error("No field with name `%s' in this class",
            governor_id->get_dispname().c_str());
      return;
    }
    FieldSpec *gov_fs=fss->get_fs_byId(*governor_id)->get_last();
    if(gov_fs && gov_fs->get_fstype()!=FS_T && gov_fs->get_fstype()!=FS_ERROR)
      error("Field `%s' is not a type field, so it cannot govern field `%s'",
            governor_id->get_dispname().c_str(), id->get_dispname().c_str());
  }

  void FieldSpec_V_VT::generate_code(output_struct *)
  {
    /* Nothing.  X.681 9.9: the field has no type of its own, so there is no
     * type descriptor to emit for the class.  Each object's setting is
     * generated by FieldSetting_Value::generate_code() against the type that
     * object gives for the governing field, which that field's own setting
     * generates. */
  }

  // =================================
  // ===== FieldSpec_O
  // =================================

  FieldSpec_O::FieldSpec_O(Identifier *p_id, ObjectClass *p_oc,
                           bool p_is_optional, Object *p_defobj)
    : FieldSpec(FS_O, p_id, p_is_optional),
      oc(p_oc), defobj(p_defobj)
  {
    if(!p_oc)
      FATAL_ERROR("NULL parameter: FieldSpec_O::FieldSpec_O()");
    if(is_optional && defobj) {
      error("OPTIONAL and DEFAULT are mutual exclusive");
      is_optional=false;
    }
  }

  FieldSpec_O::FieldSpec_O(const FieldSpec_O& p)
    : FieldSpec(p)
  {
    oc=p.oc->clone();
    defobj=p.defobj?p.defobj->clone():0;
  }

  FieldSpec_O::~FieldSpec_O()
  {
    delete oc;
    delete defobj;
  }

  void FieldSpec_O::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    oc->set_fullname(p_fullname);
    if(defobj) defobj->set_fullname(p_fullname);
  }

  void FieldSpec_O::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    Scope *scope=my_oc->get_my_scope();
    oc->set_my_scope(scope);
    if(defobj) defobj->set_my_scope(scope);
  }

  void FieldSpec_O::chk()
  {
    if(checked) return;
    oc->set_genname(my_oc->get_genname_own(), id->get_name());
    oc->chk();
    if(defobj) {
      defobj->set_my_governor(oc);
      defobj->set_genname(oc->get_genname_own(), string("_defobj_"));
      defobj->chk();
    }
    checked=true;
  }

  void FieldSpec_O::generate_code(output_struct *target)
  {
    oc->generate_code(target);
    if (defobj) defobj->generate_code(target);
  }

  // =================================
  // ===== FieldSpec_OS
  // =================================

  FieldSpec_OS::FieldSpec_OS(Identifier *p_id, ObjectClass *p_oc,
                             bool p_is_optional, ObjectSet *p_defobjset)
    : FieldSpec(FS_OS, p_id, p_is_optional),
      oc(p_oc), defobjset(p_defobjset)
  {
    if(!p_oc)
      FATAL_ERROR("NULL parameter: FieldSpec_OS::FieldSpec_OS()");
    if(is_optional && defobjset) {
      error("OPTIONAL and DEFAULT are mutual exclusive");
      is_optional=false;
    }
  }

  FieldSpec_OS::FieldSpec_OS(const FieldSpec_OS& p)
    : FieldSpec(p)
  {
    oc=p.oc->clone();
    defobjset=p.defobjset?p.defobjset->clone():0;
  }

  FieldSpec_OS::~FieldSpec_OS()
  {
    delete oc;
    delete defobjset;
  }

  void FieldSpec_OS::set_fullname(const string& p_fullname)
  {
    FieldSpec::set_fullname(p_fullname);
    oc->set_fullname(p_fullname);
    if(defobjset) defobjset->set_fullname(p_fullname);
  }

  void FieldSpec_OS::set_my_oc(OC_defn *p_oc)
  {
    FieldSpec::set_my_oc(p_oc);
    Scope *scope=my_oc->get_my_scope();
    oc->set_my_scope(scope);
    if(defobjset) defobjset->set_my_scope(scope);
  }

  void FieldSpec_OS::chk()
  {
    if(checked) return;
    oc->set_genname(my_oc->get_genname_own(), id->get_name());
    oc->chk();
    if(defobjset) {
      defobjset->set_my_governor(oc);
      defobjset->set_genname(oc->get_genname_own(), string("_defobj_"));
      defobjset->chk();
    }
    checked=true;
  }

  void FieldSpec_OS::generate_code(output_struct *target)
  {
    oc->generate_code(target);
    if (defobjset) defobjset->generate_code(target);
  }

  // =================================
  // ===== FieldSpecs
  // =================================

  FieldSpecs::FieldSpecs()
    : Node(), fs_error(0), my_oc(0)
  {
  }

  FieldSpecs::FieldSpecs(const FieldSpecs& p)
    : Node(p), fs_error(0), my_oc(0)
  {
    for(size_t i=0; i<p.fss_v.size(); i++)
      add_fs(p.fss_v[i]->clone());
  }

  FieldSpecs::~FieldSpecs()
  {
    for(size_t i=0; i<fss_v.size(); i++)
      delete fss_v[i];
    fss.clear();
    fss_v.clear();
    delete fs_error;
  }

  void FieldSpecs::set_fullname(const string& p_fullname)
  {
    Node::set_fullname(p_fullname);
    for(size_t i=0; i<fss_v.size(); i++) {
      FieldSpec *fs=fss_v[i];
      fs->set_fullname(p_fullname+"."+fs->get_id().get_dispname());
    }
  }

  void FieldSpecs::set_my_oc(OC_defn *p_oc)
  {
    my_oc=p_oc;
    for(size_t i=0; i<fss_v.size(); i++)
      fss_v[i]->set_my_oc(p_oc);
  }

  void FieldSpecs::add_fs(FieldSpec *p_fs)
  {
    if(!p_fs)
      FATAL_ERROR("NULL parameter: Asn::FieldSpecs::add_fs()");
    if(fss.has_key(p_fs->get_id().get_name())) {
      p_fs->error("A fieldspec with name `%s' already exists",
                  p_fs->get_id().get_dispname().c_str());
      delete p_fs;
      return;
    }
    fss.add(p_fs->get_id().get_name(), p_fs);
    fss_v.add(p_fs);
    p_fs->set_fullname(get_fullname()+"."+p_fs->get_id().get_dispname());
    if(my_oc) p_fs->set_my_oc(my_oc);
  }

  bool FieldSpecs::has_fs_withId(const Identifier& p_id)
  {
    return fss.has_key(p_id.get_name());
  }

  FieldSpec* FieldSpecs::get_fs_byId(const Identifier& p_id)
  {
    if(fss.has_key(p_id.get_name()))
      return fss[p_id.get_name()];
    my_oc->error("No fieldspec with name `%s'", p_id.get_dispname().c_str());
    return get_fs_error();
  }

  FieldSpec* FieldSpecs::get_fs_byIndex(size_t p_i)
  {
    if(p_i <fss_v.size())
      return fss_v[p_i];
    my_oc->error("No fieldspec at index %s", Int2string(p_i).c_str());
    return get_fs_error();
  }

  FieldSpec* FieldSpecs::get_fs_error()
  {
    if(!fs_error)
      fs_error=new FieldSpec_Error
        (new Identifier(Identifier::ID_NAME, string("<error>")), true, false);
    return fs_error;
  }

  FieldSpec* FieldSpecs::get_unique()
  {
    for(size_t i=0; i<fss_v.size(); i++) {
      FieldSpec *fs=fss_v[i];
      if (fs->get_unique()) {
        return fs;
      }
    }
    return NULL;
  }

  bool FieldSpecs::has_unique()
  {
    return get_unique() != NULL;
  }

  void FieldSpecs::chk()
  {
    FieldSpec* fs_unique = get_unique();
    if(fs_unique) {
      for(size_t i=0; i<fss_v.size(); i++) {
        FieldSpec *fs=fss_v[i];
        if(fs_unique != fs && fs->get_unique()) {
          fs->error("Identifier (UNIQUE) fieldspec with name `%s' already exists",
                    fs_unique->get_id().get_dispname().c_str());
        }
      }
    }
    for(size_t i=0; i<fss_v.size(); i++) {
      FieldSpec *fs=fss_v[i];
      Error_Context ec(fs, "In fieldspec `%s'",
                       fs->get_id().get_dispname().c_str());
      fs->chk();
    }
  }

  void FieldSpecs::generate_code(output_struct *target)
  {
    for(size_t i=0; i<fss_v.size(); i++)
      fss_v[i]->generate_code(target);
  }

  void FieldSpecs::dump(unsigned level) const
  {
    DEBUG(level, "Fieldspecs (%lu pcs.)", static_cast<unsigned long>( fss.size()));
    level++;
    for(size_t i=0; i<fss_v.size(); i++)
      fss_v[i]->dump(level);
  }

  // =================================
  // ===== OCS_Visitor
  // =================================

  OCS_Visitor* OCS_Visitor::clone() const
  {
    FATAL_ERROR("Asn::OCS_Visitor::clone()");
    return 0;
  }

  // =================================
  // ===== OCS_Node
  // =================================

  OCS_Node* OCS_Node::clone() const
  {
    FATAL_ERROR("Asn::OCS_Node::clone()");
    return 0;
  }

  void OCS_Node::dump(unsigned level) const
  {
    DEBUG(level, "OCS_Node");
  }

  // =================================
  // ===== OCS_seq
  // =================================

  OCS_seq::~OCS_seq()
  {
    for(size_t i=0; i<ocss.size(); i++)
      delete ocss[i];
    ocss.clear();
  }

  void OCS_seq::add_node(OCS_Node *p_node)
  {
    if(!p_node)
      FATAL_ERROR("NULL parameter: Asn::OCS_seq::add_node()");
    ocss.add(p_node);
  }

  OCS_Node* OCS_seq::get_nth_node(size_t p_i)
  {
    if(ocss.size()<=p_i)
      FATAL_ERROR("Asn::OCS_seq::get_nth_node()");
    return ocss[p_i];
  }

  string OCS_seq::get_dispname() const
  {
    string s;
    if(is_opt) s="[";
    for(size_t i=0; i<ocss.size(); i++) {
      if(i) s+=" ";
      s+=ocss[i]->get_dispname();
    }
    if(is_opt) s+="]";
    return s;
  }

  void OCS_seq::dump(unsigned level) const
  {
    DEBUG(level, "%soptional sequence of tokens:", is_opt?"":"not ");
    level++;
    if(opt_first_comma)
      DEBUG(level, "[,]");
    for(size_t i=0; i<ocss.size(); i++)
      ocss[i]->dump(level);
  }

  // =================================
  // ===== OCS_root
  // =================================

  string OCS_root::get_dispname() const
  {
    return seq.get_dispname();
  }

  void OCS_root::dump(unsigned level) const
  {
    seq.dump(level);
  }

  // =================================
  // ===== OCS_literal
  // =================================

  OCS_literal::OCS_literal(Identifier *p_word)
    : OCS_Node(), word(p_word)
  {
    if(!p_word)
      FATAL_ERROR("NULL parameter: Asn::OCS_literal::OCS_literal()");
  }

  OCS_literal::~OCS_literal()
  {
    delete word;
  }

  string OCS_literal::get_dispname() const
  {
    string s('`');
    if(word) s+=word->get_dispname().c_str();
    else s+=Token::get_token_name(keyword);
    s+='\'';
    return s;
  }

  void OCS_literal::dump(unsigned level) const
  {
    DEBUG(level, "literal: %s", get_dispname().c_str());
  }

  // =================================
  // ===== OCS_setting
  // =================================

  OCS_setting::OCS_setting(settingtype_t p_st, Identifier *p_id)
    : OCS_Node(), st(p_st), id(p_id)
  {
    if(!p_id)
      FATAL_ERROR("NULL parameter: Asn::OCS_setting::OCS_setting()");
  }

  OCS_setting::~OCS_setting()
  {
    delete id;
  }

  string OCS_setting::get_dispname() const
  {
    string s('<');
    switch(st) {
    case S_T: s+="Type"; break;
    case S_V: s+="Value"; break;
    case S_VS: s+="ValueSet"; break;
    case S_O: s+="Object"; break;
    case S_OS: s+="ObjectSet"; break;
    default: s+="???";
    }
    s+='>';
    return s;
  }

  void OCS_setting::dump(unsigned level) const
  {
    DEBUG(level, "%s (setting for `%s')",
          get_dispname().c_str(),
          id->get_dispname().c_str());
  }

  // =================================
  // ===== OS_Element
  // =================================

  OS_Element::~OS_Element()
  {

  }

  // =================================
  // ===== Object
  // =================================

  void Object::set_my_governor(ObjectClass *p_gov)
  {
    if(!p_gov)
      FATAL_ERROR("NULL parameter: Asn::Object::set_my_governor()");
    my_governor=p_gov;
  }

  OS_Element *Object::clone_ose() const
  {
    return clone();
  }

  void Object::set_fullname_ose(const string& p_fullname)
  {
    set_fullname(p_fullname);
  }

  void Object::set_genname_ose(const string& p_prefix, const string& p_suffix)
  {
    set_genname(p_prefix, p_suffix);
  }

  void Object::set_my_scope_ose(Scope *p_scope)
  {
    set_my_scope(p_scope);
  }

  // =================================
  // ===== FieldSetting
  // =================================

  FieldSetting::FieldSetting(Identifier *p_name)
    : Node(), Location(), name(p_name), checked(false)
  {
    if(!p_name)
      FATAL_ERROR("NULL parameter: Asn::FieldSetting::FieldSetting()");
  }

  FieldSetting::FieldSetting(const FieldSetting& p)
    : Node(p), Location(p), checked(false)
  {
    name=p.name->clone();
  }

  FieldSetting::~FieldSetting()
  {
    delete name;
  }

  void FieldSetting::set_fullname(const string& p_fullname)
  {
    Node::set_fullname(p_fullname);
    get_setting()->set_fullname(p_fullname);
  }

  void FieldSetting::set_my_scope(Scope *p_scope)
  {
    get_setting()->set_my_scope(p_scope);
  }

  void FieldSetting::set_genname(const string& p_prefix,
                                 const string& p_suffix)
  {
    get_setting()->set_genname(p_prefix, p_suffix);
  }

  // =================================
  // ===== FieldSetting_Type
  // =================================

  FieldSetting_Type::FieldSetting_Type(Identifier *p_name, Type *p_setting)
    : FieldSetting(p_name), setting(p_setting)
  {
    if(!p_setting)
      FATAL_ERROR
        ("NULL parameter: Asn::FieldSetting_Type::FieldSetting_Type()");
    setting->set_ownertype(Type::OT_FIELDSETTING, this);
  }

  FieldSetting_Type::FieldSetting_Type(const FieldSetting_Type& p)
    : FieldSetting(p)
  {
    setting=p.setting->clone();
  }

  FieldSetting_Type::~FieldSetting_Type()
  {
    delete setting;
  }

  void FieldSetting_Type::chk(FieldSpec *p_fspec)
  {
    if(checked) return;
    if(p_fspec->get_fstype()!=FieldSpec::FS_T) {
      error("Type setting was expected");
      delete setting;
      setting=new Type(Type::T_ERROR);
    }
    checked=true;
    setting->chk();
    ReferenceChain refch(setting, "While checking embedded recursions");
    setting->chk_recursions(refch);
  }

  void FieldSetting_Type::generate_code(output_struct *target)
  {
    setting->generate_code(target);
  }

  void FieldSetting_Type::dump(unsigned level) const
  {
    DEBUG(level, "field setting (type): %s", name->get_dispname().c_str());
    level++;
    setting->dump(level);
  }

  // =================================
  // ===== FieldSetting_Value
  // =================================

  FieldSetting_Value::FieldSetting_Value(Identifier *p_name, Value *p_setting)
    : FieldSetting(p_name), setting(p_setting), vt_governor(0)
  {
    if(!p_setting)
      FATAL_ERROR
        ("NULL parameter: Asn::FieldSetting_Value::FieldSetting_Value()");
  }

  FieldSetting_Value::FieldSetting_Value(const FieldSetting_Value& p)
    : FieldSetting(p), vt_governor(0)
  {
    /* vt_governor belongs to the object the setting was copied from; the copy
     * is resolved again in its own object, by OC_defn::chk_this_obj(). */
    setting=p.setting->clone();
  }

  FieldSetting_Value::~FieldSetting_Value()
  {
    delete setting;
  }

  void FieldSetting_Value::chk(FieldSpec *p_fspec)
  {
    if(checked) return;
    Type *type=0;
    switch(p_fspec->get_fstype()) {
    case FieldSpec::FS_V_FT: {
      FieldSpec_V_FT *fs=dynamic_cast<FieldSpec_V_FT*>(p_fspec);
      type=fs->get_type();
      break; }
    case FieldSpec::FS_V_VT:
      /* X.681 9.9: the governing type is this object's own setting for the
       * field the class names, resolved in OC_defn::chk_this_obj(). */
      type=vt_governor;
      if(!type) {
        error("Cannot resolve the type of this value: the field governing"
              " `%s' has no setting in this object",
              name->get_dispname().c_str());
        setting->set_valuetype(Value::V_ERROR);
        checked=true;
        return;
      }
      break;
    default:
      /* The dynamic_cast below would be NULL, and dereferencing it is how
       * this read before a second kind of value field existed. */
      error("Value setting was expected");
      setting->set_valuetype(Value::V_ERROR);
      checked=true;
      return;
    }
    setting->set_my_governor(type);
    type->chk_this_value_ref(setting);
    checked=true;
    type->chk_this_value(setting, 0, Type::EXPECTED_CONSTANT,
      INCOMPLETE_NOT_ALLOWED, OMIT_NOT_ALLOWED, SUB_CHK);
    {
      ReferenceChain refch(setting, "While checking embedded recursions");
      setting->chk_recursions(refch);
    }
    if (!semantic_check_only) {
      setting->set_genname_prefix("const_");
      setting->set_genname_recursive(setting->get_genname_own());
      setting->set_code_section(GovernedSimple::CS_PRE_INIT);
    }
  }

  void FieldSetting_Value::generate_code(output_struct *target)
  {
    const_def cdef;
    Code::init_cdef(&cdef);
    Type *type = setting->get_my_governor();
    type->generate_code_object(&cdef, setting, NULL);
    cdef.init = setting->generate_code_init(cdef.init,
      setting->get_lhs_name().c_str());
    Code::merge_cdef(target, &cdef);
    Code::free_cdef(&cdef);
  }

  void FieldSetting_Value::dump(unsigned level) const
  {
    DEBUG(level, "field setting (value): %s", name->get_dispname().c_str());
    level++;
    setting->dump(level);
  }

  // =================================
  // ===== FieldSetting_VS
  // =================================

  FieldSetting_VS::FieldSetting_VS(const FieldSetting_VS& p)
    : FieldSetting(p), vs_scope(p.vs_scope),
      vs_genname_prefix(p.vs_genname_prefix),
      vs_genname_suffix(p.vs_genname_suffix),
      vs_genname_set(p.vs_genname_set)
  {
    block_setting=p.block_setting?p.block_setting->clone():0;
    setting=p.setting?p.setting->clone():0;
  }

  FieldSetting_VS::FieldSetting_VS(Identifier *p_name, Constraint *p_setting)
    : FieldSetting(p_name), block_setting(p_setting),
      setting(new Type(Type::T_ERROR)),
      vs_scope(0), vs_genname_set(false)
  {
    if(!p_setting)
      FATAL_ERROR("NULL parameter: Asn::FieldSetting_VS::FieldSetting_VS()");
  }

  /* The three setters below are called by Obj_defn::add_fs() and
   * OC_defn::chk_this_obj() BEFORE chk() runs, and the base versions pass
   * straight through to get_setting(), which is still null at that point.
   * Each therefore stashes its argument for chk() to apply to the Type once
   * it exists.  Without this the compiler segfaults on the first object that
   * supplies a value set -- it did, while this was being written. */

  void FieldSetting_VS::set_fullname(const string& p_fullname)
  {
    Node::set_fullname(p_fullname);
    if(setting) setting->set_fullname(p_fullname);
  }

  void FieldSetting_VS::set_my_scope(Scope *p_scope)
  {
    vs_scope=p_scope;
    if(setting) setting->set_my_scope(p_scope);
  }

  void FieldSetting_VS::set_genname(const string& p_prefix,
                                    const string& p_suffix)
  {
    vs_genname_prefix=p_prefix;
    vs_genname_suffix=p_suffix;
    vs_genname_set=true;
    if(setting) setting->set_genname(p_prefix, p_suffix);
  }

  FieldSetting_VS::~FieldSetting_VS()
  {
    delete block_setting;
    delete setting;
  }

  void FieldSetting_VS::chk(FieldSpec *p_fspec)
  {
    if(checked) return;
    checked=true;
    FieldSpec_VS_FT *t_fspec=
      dynamic_cast<FieldSpec_VS_FT*>(p_fspec->get_last());
    if(!t_fspec) {
      error("Value set setting was expected");
      return; /* the placeholder from the constructor stands */
    }
    /* The value set is the field's governing type carrying this one more
     * subtype constraint.  Checking the resulting type is what rejects a
     * value of the wrong type: nothing here says yes on its own.
     *
     * The governor is rebuilt from its reference rather than cloned.  Cloning
     * carries Setting::checked with it, and FieldSpec_VS_FT::chk() has already
     * checked the governor by the time a setting is checked, so a clone's own
     * chk() would return at once and the constraint would never be looked at.
     * That is not a hypothetical: it is what made `PRIORITY {"high"}' compile
     * clean against an INTEGER governor while this was being written. */
    Type *gov=t_fspec->get_type();
    Reference *gov_ref=
      (gov->get_typetype()==Type::T_REFD) ? gov->get_Reference() : 0;
    Type *gov_pristine=t_fspec->get_pristine();
    if(!gov_ref && !gov_pristine) {
      error("Cannot resolve the governing type of this value set");
      return; /* the placeholder from the constructor stands */
    }
    delete setting;
    setting=gov_ref ? new Type(Type::T_REFD, gov_ref->clone())
                    : gov_pristine->clone();
    setting->set_ownertype(Type::OT_FIELDSETTING, this);
    setting->set_fullname(get_fullname());
    /* The GOVERNING TYPE is written in the object class's module and must
     * resolve there; the SET MEMBERS are written in the object's module and
     * must resolve in that one.  Ass_VS::chk() draws the same distinction with
     * its right_scope, and getting it wrong is not subtle: scoping the type to
     * the object's module made every CMIP error object report `There is no
     * assignment or imported symbol with name `Priority' in module `CMIP-1''
     * -- 24 of them, one per PRIORITY setting. */
    setting->set_my_scope(gov->get_my_scope());
    if(vs_genname_set)
      setting->set_genname(vs_genname_prefix, vs_genname_suffix);
    setting->set_location(*this);
    if(block_setting) {
      if(vs_scope) block_setting->set_my_scope(vs_scope);
      if(!setting->get_constraints())
        setting->add_constraints(new Constraints());
      setting->get_constraints()->add_con(block_setting);
      block_setting=0; /* ownership has moved into the type */
    }
    setting->chk();
    ReferenceChain refch(setting, "While checking embedded recursions");
    setting->chk_recursions(refch);
  }

  void FieldSetting_VS::generate_code(output_struct *)
  {
    /* Nothing: see FieldSpec_VS_FT::generate_code. */
  }

  void FieldSetting_VS::dump(unsigned level) const
  {
    DEBUG(level, "%s :=", name->get_dispname().c_str());
    if(setting) setting->dump(level+1);
    else DEBUG(level+1, "<value set, unchecked>");
  }

  // =================================
  // ===== FieldSetting_O
  // =================================

  FieldSetting_O::FieldSetting_O(Identifier *p_name, Object *p_setting)
    : FieldSetting(p_name), setting(p_setting)
  {
    if(!p_setting)
      FATAL_ERROR
        ("NULL parameter: Asn::FieldSetting_O::FieldSetting_O()");
  }

  FieldSetting_O::FieldSetting_O(const FieldSetting_O& p)
    : FieldSetting(p)
  {
    setting=p.setting->clone();
  }

  FieldSetting_O::~FieldSetting_O()
  {
    delete setting;
  }

  void FieldSetting_O::chk(FieldSpec *p_fspec)
  {
    if(checked) return;
    if(p_fspec->get_fstype()!=FieldSpec::FS_O) {
      error("Object setting was expected");
      delete setting;
      setting=new Obj_defn();
    }
    FieldSpec_O *fs=dynamic_cast<FieldSpec_O*>(p_fspec);
    ObjectClass *oc=fs->get_oc();
    setting->set_my_governor(oc);
    checked=true;
    setting->chk();
  }

  void FieldSetting_O::generate_code(output_struct *target)
  {
    setting->generate_code(target);
  }

  void FieldSetting_O::dump(unsigned level) const
  {
    DEBUG(level, "field setting (object): %s", name->get_dispname().c_str());
    level++;
    setting->dump(level);
  }

  // =================================
  // ===== FieldSetting_OS
  // =================================

  FieldSetting_OS::FieldSetting_OS(Identifier *p_name, ObjectSet *p_setting)
    : FieldSetting(p_name), setting(p_setting)
  {
    if(!p_setting)
      FATAL_ERROR
        ("NULL parameter: Asn::FieldSetting_OS::FieldSetting_OS()");
  }

  FieldSetting_OS::FieldSetting_OS(const FieldSetting_OS& p)
    : FieldSetting(p)
  {
    setting=p.setting->clone();
  }

  FieldSetting_OS::~FieldSetting_OS()
  {
    delete setting;
  }

  void FieldSetting_OS::chk(FieldSpec *p_fspec)
  {
    if(checked) return;
    if(p_fspec->get_fstype()!=FieldSpec::FS_OS) {
      error("ObjectSet setting was expected");
      delete setting;
      setting=new OS_defn();
    }
    FieldSpec_OS *fs=dynamic_cast<FieldSpec_OS*>(p_fspec);
    ObjectClass *oc=fs->get_oc();
    setting->set_my_governor(oc);
    checked=true;
    setting->chk();
  }

  void FieldSetting_OS::generate_code(output_struct *target)
  {
    setting->generate_code(target);
  }

  void FieldSetting_OS::dump(unsigned level) const
  {
    DEBUG(level, "field setting (objectset): %s",
          name->get_dispname().c_str());
    level++;
    setting->dump(level);
  }

  // =================================
  // ===== Obj_defn
  // =================================

  Obj_defn::Obj_defn(Block *p_block)
    : Object(), block(p_block), is_generated(false)
  {
    if(!p_block)
      FATAL_ERROR("NULL parameter: Asn::Obj_defn::Obj_defn()");
  }

  Obj_defn::Obj_defn()
    : Object(), block(0), is_generated(false)
  {
    set_is_erroneous();
  }

  Obj_defn::Obj_defn(const Obj_defn& p)
    : Object(p), is_generated(false)
  {
    block=p.block?p.block->clone():0;
    for(size_t i=0; i<p.fss.size(); i++)
      add_fs(p.fss.get_nth_elem(i)->clone());
  }

  Obj_defn::~Obj_defn()
  {
    delete block;
    for(size_t i=0; i<fss.size(); i++)
      delete fss.get_nth_elem(i);
    fss.clear();
  }

  void Obj_defn::set_fullname(const string& p_fullname)
  {
    Object::set_fullname(p_fullname);
    for(size_t i=0; i<fss.size(); i++) {
      FieldSetting *fs=fss.get_nth_elem(i);
      fs->set_fullname(p_fullname+"."+fs->get_name().get_dispname());
    }
  }

  void Obj_defn::set_my_scope(Scope *p_scope)
  {
    Object::set_my_scope(p_scope);
    for(size_t i=0; i<fss.size(); i++)
      fss.get_nth_elem(i)->set_my_scope(p_scope);
  }

  void Obj_defn::chk()
  {
    if(checked) return;
    if(block) parse_block();
    if(!my_governor)
      FATAL_ERROR("Asn::Obj_defn::chk()");
    my_governor->chk_this_obj(this);
    checked=true;
  }

  void Obj_defn::add_fs(FieldSetting *p_fs)
  {
    if(!p_fs)
      FATAL_ERROR("NULL parameter: Asn::Obj_defn::add_fs()");
    if(fss.has_key(p_fs->get_name().get_name())) {
      error("This object already has a field setting with name `%s'",
            p_fs->get_name().get_dispname().c_str());
      delete p_fs;
      return;
    }
    fss.add(p_fs->get_name().get_name(), p_fs);
    p_fs->set_my_scope(my_scope);
    p_fs->set_fullname(get_fullname()+"."+p_fs->get_name().get_dispname());
  }

  bool Obj_defn::has_fs_withName(const Identifier& p_name)
  {
    if(block) parse_block();
    return fss.has_key(p_name.get_name());
  }

  FieldSetting* Obj_defn::get_fs_byName(const Identifier& p_name)
  {
    if(block) parse_block();
    const string& s=p_name.get_name();
    if(fss.has_key(s))
      return fss[s];
    if(!is_erroneous)
      error("No field setting with identifier `%s' in object `%s'",
            p_name.get_dispname().c_str(), get_fullname().c_str());
    return 0;
  }

  bool Obj_defn::has_fs_withName_dflt(const Identifier& p_name)
  {
    chk();
    if(is_erroneous) return true;
    if(fss.has_key(p_name.get_name())) return true;
    if(my_governor->get_fss()->has_fs_withId(p_name)
       && my_governor->get_fss()->get_fs_byId(p_name)->has_default())
      return true;
    return false;
  }

  Setting* Obj_defn::get_setting_byName_dflt(const Identifier& p_name)
  {
    chk();
    const string& s=p_name.get_name();
    if(fss.has_key(s))
      return fss[s]->get_setting();
    if(my_governor->get_fss()->has_fs_withId(p_name)) {
      FieldSpec *fs=my_governor->get_fss()->get_fs_byId(p_name);
      if(fs->has_default())
        return fs->get_default();
    }
    if(!is_erroneous)
      error("No field setting or default with identifier `%s' in object `%s'",
            p_name.get_dispname().c_str(), get_fullname().c_str());
    return 0;
  }

  Value* Obj_defn::get_unique_fs_value()
  {
    FieldSpec* fspec = my_governor->get_fss()->get_unique();
    if (!fspec) return NULL;

    if (!has_fs_withName(fspec->get_id())) {
      return NULL;
    }

    FieldSetting* fs = get_fs_byName(fspec->get_id());
    if(!fs) return NULL;

    Setting* s = fs->get_setting();
    if(!s) return NULL;

    if(s->get_st() != Setting::S_V) return NULL;

    return dynamic_cast<Value*>(s);
  }

  void Obj_defn::parse_block()
  {
    if(!block) return;
    if(!my_governor)
      FATAL_ERROR("Asn::Obj_defn::parse_block():"
                               " my_governor not set");
    OCSV_Parser *ocsv_parser=new OCSV_Parser(block->get_TokenBuf(), this);
    my_governor->get_ocs()->accept(*ocsv_parser);
    delete ocsv_parser;
    delete block; block=0;
  }

  void Obj_defn::generate_code(output_struct *target)
  {
    if(is_generated) return;
    is_generated=true;
    for(size_t i=0; i<fss.size(); i++)
      fss.get_nth_elem(i)->generate_code(target);
  }

  void Obj_defn::dump(unsigned level) const
  {
    DEBUG(level, "Object definition");
    if(block)
      DEBUG(level, "with unparsed block");
    else {
      DEBUG(level, "with field settings:");
      level++;
      for(size_t i=0; i<fss.size(); i++)
        fss.get_nth_elem(i)->dump(level);
    }
  }

  // =================================
  // ===== Obj_refd
  // =================================

  Obj_refd::Obj_refd(Reference *p_ref)
    : Object(), ref(p_ref), o_error(0), o_refd(0), o_defn(0)
  {
    if(!p_ref)
      FATAL_ERROR("NULL parameter: Asn::Obj_refd::Obj_refd()");
  }

  Obj_refd::Obj_refd(const Obj_refd& p)
    : Object(p), o_error(0), o_refd(0), o_defn(0)
  {
    ref=p.ref->clone();
  }

  Obj_refd::~Obj_refd()
  {
    delete ref;
    delete o_error;
  }

  void Obj_refd::set_my_scope(Scope *p_scope)
  {
    Object::set_my_scope(p_scope);
    ref->set_my_scope(p_scope);
  }

  void Obj_refd::set_fullname(const string& p_fullname)
  {
    Object::set_fullname(p_fullname);
    ref->set_fullname(p_fullname);
  }

  Obj_defn* Obj_refd::get_refd_last(ReferenceChain *refch)
  {
    if(!o_defn) {
      bool destroy_refch=false;
      if(!refch) {
        refch=new ReferenceChain(ref, "While searching referenced Object");
        destroy_refch=true;
      }
      o_defn=get_refd(refch)->get_refd_last(refch);
      if(destroy_refch) delete refch;
    }
    return o_defn;
  }

  Object* Obj_refd::get_refd(ReferenceChain *refch)
  {
    if(refch && !refch->add(get_fullname())) goto error;
    if(!o_refd) {
      Common::Assignment *ass=ref->get_refd_assignment();
      if(!ass) goto error;
      Setting *setting=ref->get_refd_setting();
      if (!setting || setting->get_st()==Setting::S_ERROR) goto error;
      o_refd=dynamic_cast<Object*>(setting);
      if(!o_refd) {
        error("This is not an objectreference: `%s'",
              ref->get_dispname().c_str());
        goto error;
      }
    }
    goto end;
  error:
    o_error=new Obj_defn();
    o_error->set_my_governor(my_governor);
    o_refd=o_error;
  end:
    return o_refd;
  }

  void Obj_refd::chk()
  {
    if(checked) return;
    checked=true;
    if(!my_governor)
      FATAL_ERROR("Asn::Obj_refd::chk()");
    if(get_refd_last()->get_my_governor()->get_refd_last()
       !=my_governor->get_refd_last()) {
      error("ObjectClass mismatch: Object of class `%s' was expected"
            " instead of `%s'",
            my_governor->get_refd_last()->get_fullname().c_str(),
            get_refd_last()->get_my_governor()->get_refd_last()
            ->get_fullname().c_str());
      o_error=new Obj_defn();
      o_error->set_is_erroneous();
      o_error->set_my_governor(my_governor);
      o_refd=o_error;
    }
  }

  void Obj_refd::generate_code(output_struct *target)
  {
    Obj_defn *refd_last = get_refd_last();
    if (my_scope->get_scope_mod_gen() ==
       refd_last->get_my_scope()->get_scope_mod_gen())
      refd_last->generate_code(target);
  }

  void Obj_refd::dump(unsigned level) const
  {
    DEBUG(level, "objectreference");
    level++;
    ref->dump(level);
  }

  // =================================
  // ===== OSE_Visitor
  // =================================

  OSE_Visitor *OSE_Visitor::clone() const
  {
    FATAL_ERROR("Asn::OSE_Visitor::clone()");
    return 0;
  }

  // =================================
  // ===== ObjectSet
  // =================================

  void ObjectSet::set_my_governor(ObjectClass *p_gov)
  {
    if(!p_gov)
      FATAL_ERROR("NULL parameter: Asn::ObjectSet::set_my_governor()");
    my_governor=p_gov;
  }

  // =================================
  // ===== Objects
  // =================================

  Objects::Objects(const Objects& p)
    : Node(p)
  {
    objs.replace(0, 0, &p.objs);
  }

  Objects::~Objects()
  {
    objs.clear();
  }

  void Objects::add_objs(Objects *p_objs)
  {
    if(!p_objs)
      FATAL_ERROR("NULL parameter: Asn::Objects::add_objs()");
    objs.replace(objs.size(), 0, &p_objs->objs);
  }

  void Objects::dump(unsigned level) const
  {
    for(size_t i=0; i<objs.size(); i++)
      objs[i]->dump(level);
  }

  // =================================
  // ===== OSEV_objcollctr
  // =================================

  OSEV_objcollctr::OSEV_objcollctr(ObjectSet& parent)
    : OSE_Visitor(0)
  {
    governor=parent.get_my_governor()->get_refd_last();
    loc=&parent;
    objs=new Objects();
    visdes.add(parent.get_refd_last(), 0);
  }

  OSEV_objcollctr::OSEV_objcollctr(const Location *p_loc,
                                   ObjectClass *p_governor)
    : OSE_Visitor(p_loc)
  {
    if(!p_governor)
      FATAL_ERROR("Asn::OSEV_objcollctr::OSEV_objcollctr()");
    governor=p_governor->get_refd_last();
    objs=new Objects();
  }

  OSEV_objcollctr::~OSEV_objcollctr()
  {
    delete objs;
    visdes.clear();
  }

  void OSEV_objcollctr::visit_Object(Object& p)
  {
    visit_Object_from_ObjectSet(p);
  }

  void OSEV_objcollctr::visit_Object_from_ObjectSet(Object& p, ObjectSet* os)
  {
    Obj_defn *o = p.get_refd_last();
    if(o->get_is_erroneous()) return;
    if(visdes.has_key(o)) {
      /* The same object reached twice.  An object set is a set: X.681 12.4
       * forbids two *different* objects with the same identifier (UNIQUE)
       * field value, and that is checked in OS_defn::chk(); one object
       * appearing twice is one member, and the unions of published modules do
       * this freely.  X.521's OrganizationalAttributeSet is `{description |
       * LocaleAttributeSet | PostalAttributeSet | ...}' with streetAddress in
       * both of those, and X.413's GeneralMatchingRules names
       * mSStringCaseSensitiveMatch and oRNameMatch in its root and again among
       * its extension additions.  Taking it once is the whole of the work. */
      return;
    }
    if(o->get_my_governor()->get_refd_last()!=governor) {
      loc->error("Objects of objectclass `%s' are expected; "
                 "`%s' is object of class `%s'",
                 governor->get_fullname().c_str(),
                 p.get_fullname().c_str(),
                 p.get_my_governor()->get_refd_last()->get_fullname().c_str());
      return;
    }
    visdes.add(o, 0);
    objs->add_o(o);
  }

  void collect_objects_along_fieldpath(Obj_defn *p_obj, FieldName *p_path,
                                       vector<Obj_defn>& p_result)
  {
    size_t nof_steps = p_path ? p_path->get_nof_fields() : 1;
    vector<Obj_defn> t_curr;
    t_curr.add(p_obj);
    for(size_t step=0; step+1<nof_steps; step++) {
      const Identifier *step_id = p_path->get_field_byIndex(step);
      vector<Obj_defn> t_next;
      for(size_t i=0; i<t_curr.size(); i++) {
        Obj_defn *t_obj = t_curr[i];
        if(!t_obj->has_fs_withName_dflt(*step_id)) continue;
        Setting *t_setting = t_obj->get_setting_byName_dflt(*step_id);
        if(ObjectSet *t_os = dynamic_cast<ObjectSet*>(t_setting)) {
          Objects *t_objs = t_os->get_refd_last()->get_objs();
          for(size_t j=0; j<t_objs->get_nof_objs(); j++)
            t_next.add(t_objs->get_obj_byIndex(j)->get_refd_last());
        }
        else if(Object *t_o = dynamic_cast<Object*>(t_setting)) {
          t_next.add(t_o->get_refd_last());
        }
      }
      t_curr.clear();
      for(size_t i=0; i<t_next.size(); i++) t_curr.add(t_next[i]);
      t_next.clear();
    }
    for(size_t i=0; i<t_curr.size(); i++) p_result.add(t_curr[i]);
    t_curr.clear();
  }

  void OSEV_objcollctr::visit_OS_refd(OS_refd& p)
  {
    visit_ObjectSet(p);
  }

  void OSEV_objcollctr::visit_ObjectSet(ObjectSet& p, bool force)
  {
    OS_defn& os=*p.get_refd_last();
    if(os.get_my_governor()->get_refd_last()!=governor) {
      loc->error("Objects of objectclass `%s' are expected; "
                 "`%s' is objectset of class `%s'",
                 governor->get_fullname().c_str(),
                 p.get_fullname().c_str(),
                 os.get_my_governor()->get_refd_last()->get_fullname().c_str());
      return;
    }
    if(visdes.has_key(&os)) {
      if(!force) return;
    }
    else visdes.add(&os, 0);
    Objects *other_objs=os.get_objs();
    for(size_t i=0; i<other_objs->get_nof_objs(); i++)
      visit_Object_from_ObjectSet(*other_objs->get_obj_byIndex(i), &p);
  }

  Objects* OSEV_objcollctr::give_objs()
  {
    Objects *tmp_objs=objs;
    objs=0;
    return tmp_objs;
  }

  // =================================
  // ===== OSEV_checker
  // =================================

  OSEV_checker::OSEV_checker(const Location *p_loc, ObjectClass *p_governor)
    : OSE_Visitor(p_loc), governor(p_governor)
  {
    if(!p_governor)
      FATAL_ERROR("NULL parameter: Asn::OSEV_checker::OSEV_checker()");
    gov_defn=p_governor->get_refd_last();
  }

  void OSEV_checker::visit_Object(Object& p)
  {
    p.set_my_governor(governor);
    p.chk();
  }

  void OSEV_checker::visit_OS_refd(OS_refd& p)
  {
    p.set_my_governor(governor);
    p.chk();
  }

  // =================================
  // ===== OSEV_codegen
  // =================================

  void OSEV_codegen::visit_Object(Object& p)
  {
    p.generate_code(target);
  }

  void OSEV_codegen::visit_OS_refd(OS_refd& p)
  {
    p.generate_code(target);
  }

  // =================================
  // ===== OS_defn
  // =================================

  OS_defn::OS_defn()
    : ObjectSet(), block(0), objs(0), is_generated(false), extensible(false),
      asking_extensible(false), asking_governor(false)
  {
    oses=new vector<OS_Element>();
    excl_oses=new vector<OS_Element>();
    excl_of=new vector<size_t>();
  }

  OS_defn::OS_defn(Block *p_block)
    : ObjectSet(), block(p_block), objs(0), is_generated(false),
      extensible(false), asking_extensible(false), asking_governor(false)
  {
    if(!p_block)
      FATAL_ERROR("NULL parameter: Asn::OS_defn::OS_defn()");
    oses=new vector<OS_Element>();
    excl_oses=new vector<OS_Element>();
    excl_of=new vector<size_t>();
  }

  OS_defn::OS_defn(Objects *p_objs)
    : ObjectSet(), block(0), objs(p_objs), is_generated(false),
      extensible(false), asking_extensible(false), asking_governor(false)
  {
    if(!p_objs)
      FATAL_ERROR("NULL parameter: Asn::OS_defn::OS_defn()");
    oses=new vector<OS_Element>();
    excl_oses=new vector<OS_Element>();
    excl_of=new vector<size_t>();
  }

  OS_defn::OS_defn(const OS_defn& p)
    : ObjectSet(p), objs(0), is_generated(false), extensible(p.extensible),
      asking_extensible(false), asking_governor(false)
  {
    block=p.block?p.block->clone():0;
    oses=new vector<OS_Element>();
    for(size_t i=0; i<p.oses->size(); i++)
      oses->add((*p.oses)[i]->clone_ose());
    excl_oses=new vector<OS_Element>();
    excl_of=new vector<size_t>();
    for(size_t i=0; i<p.excl_oses->size(); i++) {
      excl_oses->add((*p.excl_oses)[i]->clone_ose());
      excl_of->add(new size_t(*(*p.excl_of)[i]));
    }
  }

  OS_defn::~OS_defn()
  {
    delete block;
    delete objs;
    for(size_t i=0; i<oses->size(); i++)
      delete (*oses)[i];
    oses->clear();
    delete oses;
    for(size_t i=0; i<excl_oses->size(); i++)
      delete (*excl_oses)[i];
    excl_oses->clear();
    delete excl_oses;
    for(size_t i=0; i<excl_of->size(); i++)
      delete (*excl_of)[i];
    excl_of->clear();
    delete excl_of;
  }

  void OS_defn::steal_oses(OS_defn *other_os)
  {
    if(!oses || objs || !other_os || !other_os->oses || other_os->objs)
      FATAL_ERROR("Asn::OS_defn::steal_oses()");
    // The exclusions come too, each still pointing at its own term: the terms
    // are about to sit after the ones already here, so the indices shift by
    // however many that is.
    size_t base = oses->size();
    oses->replace(oses->size(), 0, other_os->oses);
    other_os->oses->clear();
    for(size_t i=0; i<other_os->excl_oses->size(); i++) {
      excl_oses->add((*other_os->excl_oses)[i]);
      excl_of->add(new size_t(base + *(*other_os->excl_of)[i]));
    }
    other_os->excl_oses->clear();
    for(size_t i=0; i<other_os->excl_of->size(); i++)
      delete (*other_os->excl_of)[i];
    other_os->excl_of->clear();
    if (other_os->extensible) extensible = true;
    delete other_os;
  }

  void OS_defn::steal_excl_from(OS_defn *other_os)
  {
    if(!other_os || !other_os->oses || other_os->objs)
      FATAL_ERROR("Asn::OS_defn::steal_excl_from()");
    for(size_t i=0; i<other_os->oses->size(); i++)
      add_excl_ose((*other_os->oses)[i]);
    other_os->oses->clear();
    delete other_os;
  }

  void OS_defn::add_excl_ose(OS_Element *p_ose)
  {
    if(!p_ose)
      FATAL_ERROR("NULL parameter: Asn::OS_defn::add_excl_ose");
    if(oses->size()==0)
      FATAL_ERROR("Asn::OS_defn::add_excl_ose(): no term to exclude from");
    excl_oses->add(p_ose);
    excl_of->add(new size_t(oses->size()-1));
  }

  bool OS_defn::is_extensible()
  {
    if (extensible) return true;
    if (asking_extensible) return false; // a cycle; reported elsewhere
    if (block) parse_block();
    asking_extensible = true;
    bool ret = false;
    for (size_t i = 0; i < oses->size(); i++) {
      /* A set that takes its objects from an extensible one is itself open:
       * `{{MTSBindExtensions}}', as X.411 passes it, is a set of one reference
       * to a set whose marker is the one that matters. */
      OS_refd *ose_refd = dynamic_cast<OS_refd*>((*oses)[i]);
      if (ose_refd == NULL) continue;
      OS_defn *refd_last = ose_refd->get_refd_last();
      if (refd_last != NULL && refd_last != this &&
          refd_last->is_extensible()) {
        ret = true;
        break;
      }
    }
    asking_extensible = false;
    return ret;
  }

  OC_defn* OS_defn::get_element_governor()
  {
    if (asking_governor) return 0; // a cycle; reported elsewhere
    if (block) parse_block();
    asking_governor = true;
    OC_defn *ret = 0;
    for (size_t i = 0; i < oses->size() && ret == 0; i++) {
      if (OS_refd *ose_refd = dynamic_cast<OS_refd*>((*oses)[i])) {
        OS_defn *refd_last = ose_refd->get_refd_last();
        if (refd_last != 0 && refd_last != this) {
          ObjectClass *t_oc = refd_last->get_my_governor();
          if (t_oc != 0) ret = t_oc->get_refd_last();
        }
      }
      else if (Obj_refd *ose_obj = dynamic_cast<Obj_refd*>((*oses)[i])) {
        Obj_defn *refd_last = ose_obj->get_refd_last();
        ObjectClass *t_oc = refd_last != 0 ? refd_last->get_my_governor() : 0;
        if (t_oc != 0) ret = t_oc->get_refd_last();
      }
    }
    asking_governor = false;
    return ret;
  }

  OS_defn* OS_defn::get_refd_last(ReferenceChain *refch)
  {
    // `{A EXCEPT B}' holds one element and is not the set A: what it is, is
    // less than A, so it cannot stand in for it.
    if(excl_oses->size()>0) return this;
    if(oses->size()!=1) return this;
    OS_refd* ref=dynamic_cast<OS_refd*>((*oses)[0]);
    if(!ref) return this;
    OS_defn* reflast=0;
    bool destroy_refch=false;
    if(!refch) {
      refch=new ReferenceChain
        (this, "While searching quasi-referenced ObjectSet");
      destroy_refch=true;
    }
    refch->add(get_fullname());
    reflast=ref->get_refd_last(refch);
    if(destroy_refch) delete refch;
    return reflast;
  }

  void OS_defn::set_fullname(const string& p_fullname)
  {
    ObjectSet::set_fullname(p_fullname);
    for(size_t i=0; i<oses->size(); i++)
      (*oses)[i]->set_fullname_ose(p_fullname+"."+Int2string(i+1));
    for(size_t i=0; i<excl_oses->size(); i++)
      (*excl_oses)[i]->set_fullname_ose
        (p_fullname+".except"+Int2string(i+1));
  }

  void OS_defn::set_my_scope(Scope *p_scope)
  {
    ObjectSet::set_my_scope(p_scope);
    for(size_t i=0; i<oses->size(); i++)
      (*oses)[i]->set_my_scope_ose(p_scope);
    for(size_t i=0; i<excl_oses->size(); i++)
      (*excl_oses)[i]->set_my_scope_ose(p_scope);
  }

  void OS_defn::add_ose(OS_Element *p_ose)
  {
    if(!p_ose)
      FATAL_ERROR("NULL parameter: Asn::OS_defn::add_ose");
    oses->add(p_ose);
  }

  size_t OS_defn::get_nof_objs()
  {
    if(!objs) create_objs();
    return objs->get_nof_objs();
  }

  Object* OS_defn::get_obj_byIndex(size_t p_i)
  {
    if(!objs) create_objs();
    return objs->get_obj_byIndex(p_i);
  }

  Objects* OS_defn::get_objs()
  {
    if(!objs) create_objs();
    return objs;
  }

  void OS_defn::parse_block()
  {
    if(!block) return;
    Node *node=block->parse(KW_Block_ObjectSetSpec);
    OS_defn *tmp=dynamic_cast<OS_defn*>(node);
    if(tmp){
		set_location(*tmp);
		delete block; block=0;
		delete oses;
		oses=tmp->oses;
		tmp->oses=new vector<OS_Element>();
		delete excl_oses; delete excl_of;
		excl_oses=tmp->excl_oses; excl_of=tmp->excl_of;
		tmp->excl_oses=new vector<OS_Element>();
		tmp->excl_of=new vector<size_t>();
		if (tmp->extensible) extensible=true;
		delete tmp;
    }else{
    	delete block; block=0;
		delete oses;
    	oses = new vector<OS_Element>();
    }
    set_fullname(get_fullname());
    set_my_scope(get_my_scope());
  }

  void OS_defn::chk()
  {
    if(checked) return;
    if(block) parse_block();
    if(!my_governor)
      FATAL_ERROR("Asn::OS_defn::chk()");
    Error_Context cntxt(this, "In objectset definition `%s'",
                        get_fullname().c_str());
    OSEV_checker osev(this, my_governor);
    for(size_t i=0; i<oses->size(); i++) {
      OS_Element *ose=(*oses)[i];
      ose->set_genname_ose(get_genname_own(), Int2string(i + 1));
      ose->accept(osev);
    }
    // The excluded elements are checked as well: X.680 50 says what is removed
    // has to be of the same class as what it is removed from, and an object
    // that does not exist should be reported, not quietly subtracted.
    for(size_t i=0; i<excl_oses->size(); i++) {
      OS_Element *ose=(*excl_oses)[i];
      ose->set_genname_ose(get_genname_own(), string("except")
                           + Int2string(i + 1));
      ose->accept(osev);
    }
    checked=true;
    if(!objs) create_objs();
    if(!objs) return;
    size_t size = objs->get_nof_objs();
    if(size == 0 || size != oses->size()) return;
    for(size_t i=0; i<size-1; i++) {
      Value* v1 = objs->get_obj_byIndex(i)->get_unique_fs_value();
      if(!v1) continue;

      for(size_t j=i+1; j<size; j++) {
        Value* v2 = objs->get_obj_byIndex(j)->get_unique_fs_value();
        if(!v2) continue;

        if((*v2) == (*v1)) {
          Object *o1 = dynamic_cast<Object*>((*oses)[i]);
          Object *o2 = dynamic_cast<Object*>((*oses)[j]);
          warning("Objects `%s' and `%s' in the set have the same "
            "identifier (UNIQUE) field value",
            o1->get_fullname().c_str(), o2->get_fullname().c_str());
          note("If this is intentional, consider removing the UNIQUE "
            "keyword from the information object class definition");
          note("BER and OER decoding of this set might fail due to this conflict");
        }
      }
    }
  }

  void OS_defn::create_objs()
  {
    if(objs) return;
    if(!my_governor)
      FATAL_ERROR("Asn::OS_defn::create_objs()");
    if(!checked) chk();
    Error_Context cntxt(this, "While exploring objectset definition `%s'",
                        get_fullname().c_str());
    OSEV_objcollctr osev(*this);
    for(size_t i=0; i<oses->size(); i++) {
      if(excl_oses->size()==0) { (*oses)[i]->accept(osev); continue; }
      /* This term has something excepted from it.  Collect the term and the
       * exclusions into sets of their own, then offer the collector only what
       * survives: the main collector keeps the governor check and the
       * one-object-twice-is-one-member rule for all three. */
      bool any=false;
      for(size_t k=0; k<excl_of->size() && !any; k++)
        if(*(*excl_of)[k]==i) any=true;
      if(!any) { (*oses)[i]->accept(osev); continue; }
      OSEV_objcollctr term(this, my_governor);
      (*oses)[i]->accept(term);
      OSEV_objcollctr gone(this, my_governor);
      for(size_t k=0; k<excl_of->size(); k++)
        if(*(*excl_of)[k]==i) (*excl_oses)[k]->accept(gone);
      Objects *kept=term.get_objs(), *removed=gone.get_objs();
      for(size_t j=0; j<kept->get_nof_objs(); j++) {
        Obj_defn *o=kept->get_obj_byIndex(j)->get_refd_last();
        bool drop=false;
        for(size_t k=0; k<removed->get_nof_objs() && !drop; k++)
          if(removed->get_obj_byIndex(k)->get_refd_last()==o) drop=true;
        if(!drop) osev.visit_Object(*o);
      }
    }
    objs=osev.give_objs();
  }

  void OS_defn::generate_code(output_struct *target)
  {
    if (is_generated) return;
    is_generated = true;
    OSEV_codegen osev(this, target);
    for(size_t i=0; i<oses->size(); i++)
      (*oses)[i]->accept(osev);
  }

  void OS_defn::dump(unsigned level) const
  {
    DEBUG(level, "ObjectSet definition");
    if(block) DEBUG(level, "with unparsed block");
    if(objs) {
      DEBUG(level, "with collected objects (%lu pcs)",
        static_cast<unsigned long>( objs->get_nof_objs()));
      objs->dump(level+1);
    }
    else DEBUG(level, "with uncollected objects");
  }

  // =================================
  // ===== OS_refd
  // =================================

  OS_refd::OS_refd(Reference *p_ref)
    : ObjectSet(), OS_Element(), ref(p_ref), os_error(0),
      os_refd(0), os_defn(0)
  {
    if(!p_ref)
      FATAL_ERROR("NULL parameter: Asn::OS_refd::OS_refd()");
  }

  OS_refd::OS_refd(const OS_refd& p)
    : ObjectSet(p), OS_Element(p), os_error(0), os_refd(0), os_defn(0)
  {
    ref=p.ref->clone();
  }

  string OS_refd::create_stringRepr()
  {
    return get_refd_last()->get_stringRepr();
  }

  OS_refd::~OS_refd()
  {
    delete ref;
    delete os_error;
  }

  void OS_refd::set_my_scope(Scope *p_scope)
  {
    ObjectSet::set_my_scope(p_scope);
    ref->set_my_scope(p_scope);
  }

  ObjectSet* OS_refd::get_refd(ReferenceChain *refch)
  {
    if(refch) refch->add(get_fullname());
    if(!os_refd) {
      Setting *setting=0;
      Common::Assignment *ass=ref->get_refd_assignment();
      if(!ass) goto error;
      setting=ref->get_refd_setting();
      /* get_refd_setting() may return NULL and this dereferenced it blind.
       * Obj_refd::get_refd() guards the identical call with `!setting ||',
       * so the idiom is this file's own; OS_refd did not.  Unreachable until
       * a producer for FS_VS_FT existed -- the fieldspec was FS_ERROR and
       * left by an earlier exit -- after which Titan's own
       * regression_test/ASN1/parse/Test2_known_errors.asn faults here.
       * AddressSanitizer on a clean -O0 build names it: SEGV at
       * Setting::get_st(), Setting.hh:364, via OS_refd::get_refd().  An -O1
       * build does not fault, the dereference being undefined behaviour the
       * optimiser is free to assume away, so -O1 hides it rather than fixing
       * it. */
      if(!setting) goto error;
      if(setting->get_st()==Setting::S_ERROR) goto error;
      os_refd=dynamic_cast<ObjectSet*>(setting);
      if(!os_refd) {
        error("This is not an objectsetreference: `%s'",
              ref->get_dispname().c_str());
        goto error;
      }
      goto end;
    error:
      /* create an empty ObjectSet */
      os_error=new OS_defn();
      os_error->set_my_governor(my_governor);
      os_refd=os_error;
    }
  end:
    return os_refd;
  }

  OS_defn* OS_refd::get_refd_last(ReferenceChain *refch)
  {
    if(!os_defn) {
      bool destroy_refch=false;
      if(!refch) {
        refch=new ReferenceChain(ref, "While searching referenced ObjectSet");
        destroy_refch=true;
      }
      ObjectSet *t_os = get_refd(refch);
      os_defn= t_os->get_refd_last(refch);
      if(destroy_refch) delete refch;
    }
    return os_defn;
  }

  size_t OS_refd::get_nof_objs()
  {
    return get_refd_last()->get_nof_objs();
  }

  Object* OS_refd::get_obj_byIndex(size_t p_i)
  {
    return get_refd_last()->get_obj_byIndex(p_i);
  }

  void OS_refd::chk()
  {
    if(checked) return;
    checked=true;
    if(!my_governor)
      FATAL_ERROR("Asn::OS_refd::chk()");
    ObjectClass *my_class = my_governor->get_refd_last();
    ObjectClass *refd_class =
      get_refd_last()->get_my_governor()->get_refd_last();
    if (my_class != refd_class) {
      error("ObjectClass mismatch: ObjectSet of class `%s' was expected "
            "instead of `%s'", my_class->get_fullname().c_str(),
            refd_class->get_fullname().c_str());
      os_error=new OS_defn();
      os_error->set_my_governor(my_governor);
      os_refd=os_error;
    }
  }

  void OS_refd::generate_code(output_struct *target)
  {
    OS_defn *refd_last = get_refd_last();
    if(my_scope->get_scope_mod_gen() ==
       refd_last->get_my_scope()->get_scope_mod_gen())
      refd_last->generate_code(target);
  }

  void OS_refd::dump(unsigned level) const
  {
    DEBUG(level, "objectsetreference");
    level++;
    ref->dump(level);
  }

  OS_Element *OS_refd::clone_ose() const
  {
    return clone();
  }

  void OS_refd::set_fullname_ose(const string& p_fullname)
  {
    set_fullname(p_fullname);
  }

  void OS_refd::set_genname_ose(const string& p_prefix, const string& p_suffix)
  {
    set_genname(p_prefix, p_suffix);
  }

  void OS_refd::set_my_scope_ose(Scope *p_scope)
  {
    set_my_scope(p_scope);
  }

} // namespace Asn

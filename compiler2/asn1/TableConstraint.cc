/******************************************************************************
 * Copyright (c) 2000-2026 Ericsson Telecom AB
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors:
 *   Balasko, Jeno
 *   Delic, Adam
 *   Raduly, Csaba
 *   Szabo, Bence Janos
 *
 ******************************************************************************/
#include "TableConstraint.hh"
#include "../Identifier.hh"
#include "Object.hh"
#include "Ref.hh"
#include "TokenBuf.hh"
// FIXME TableConstraint does not use Token or TokenBuf at all.
// TokenBuf.hh just happens to drag in everything that TableConstraint needs.

#include "../CompField.hh"

namespace Asn {

  // =================================
  // ===== AtNotation
  // =================================

  AtNotation::AtNotation(int p_levels, FieldName *p_cids)
    : Node(), levels(p_levels), correction_needed(false),
      cids(p_cids), oc_fieldname(0), firstcomp(0), lastcomp(0)
  {
    if(!p_cids)
      FATAL_ERROR("NULL parameter: Asn::AtNotation::AtNotation()");
  }

  AtNotation::AtNotation(const AtNotation& p)
    : Node(p), levels(p.levels), oc_fieldname(0),
      firstcomp(0), lastcomp(0)
  {
    cids=p.cids->clone();
  }

  AtNotation::~AtNotation()
  {
    delete cids;
    delete oc_fieldname;
  }

  void AtNotation::set_oc_fieldname(const Identifier& p_oc_fieldname)
  {
    if(oc_fieldname)
      FATAL_ERROR("Asn::AtNotation::set_ocfieldname()");
    oc_fieldname=p_oc_fieldname.clone();
  }

  string AtNotation::get_dispname() const
  {
    string s('@');
    for(int i=0; i<levels; i++) s+=".";
    s+=cids->get_dispname();
    return s;
  }

  // =================================
  // ===== AtNotations
  // =================================

  AtNotations::AtNotations(const AtNotations& p)
    : Node(p)
  {
    for(size_t i=0; i<p.ans.size(); i++)
      ans.add(p.ans[i]->clone());
  }

  AtNotations::~AtNotations()
  {
    for(size_t i=0; i<ans.size(); i++) delete ans[i];
    ans.clear();
  }

  void AtNotations::add_an(AtNotation *p_an)
  {
    if(!p_an)
      FATAL_ERROR("NULL parameter: Asn::AtNotations::add_an()");
    ans.add(p_an);
  }

  // =================================
  // ===== TableConstraint
  // =================================

  TableConstraint::TableConstraint(Block *p_block_os, Block *p_block_ans)
    : Constraint(CT_TABLE), block_os(p_block_os), block_ans(p_block_ans),
      os(0), ans(0), consdtype(0), oc_fieldname(0)
  {
    if(!block_os)
      FATAL_ERROR("NULL parameter: Asn::TableConstraint::TableConstraint()");
  }

  TableConstraint::TableConstraint(const TableConstraint& p)
    : Constraint(p), consdtype(0), oc_fieldname(0)
  {
    block_os=p.block_os?p.block_os->clone():0;
    block_ans=p.block_ans?p.block_ans->clone():0;
    os=p.os?p.os->clone():0;
    ans=p.ans?p.ans->clone():0;
  }

  TableConstraint::~TableConstraint()
  {
    delete block_os;
    delete block_ans;
    delete os;
    delete ans;
  }

  void TableConstraint::chk()
  {
    if(checked) return;
    checked=true;
    parse_blocks();
    if(!my_type)
      FATAL_ERROR("Asn::TableConstraint::chk()");
    os->set_my_scope(my_type->get_my_scope());
    os->set_fullname(my_type->get_fullname()+".<tableconstraint-os>");
    os->set_genname(my_type->get_genname_own(), string("os"));
    // search the constrained type (not the reference to it)
    consdtype=my_type;
    bool ok=false;
    while(true) {
      Type::typetype_t t=consdtype->get_typetype();
      if(t==Type::T_OPENTYPE || t==Type::T_OCFT) {
        ok=true;
        break;
      }
      else if(t==Type::T_ERROR) {
        return;
      }
      else if(consdtype->is_ref())
        consdtype=consdtype->get_type_refd();
      else break;
    }
    if(!ok) {
      my_type->error("TableConstraint can only be applied to"
                     " ObjectClassFieldType");
      return;
    }
    // consdtype is ok
    if(consdtype->get_typetype()==Type::T_OCFT) {
      // componentrelationconstraint ignored for this...
      oc_fieldname=&consdtype->get_oc_fieldname();
      os->set_my_governor(get_os_governor());
      os->chk();
    }
    else if(consdtype->get_typetype()==Type::T_OPENTYPE) {
      consdtype->set_my_tableconstraint(this);
      oc_fieldname=&consdtype->get_oc_fieldname();
      os->set_my_governor(get_os_governor());
      os->chk();
      if(ans) {
        // componentrelationconstraint...
        /* An actual parameter is the root of an assignment of its own, so the
         * climb towards an enclosing SEQUENCE or SET has to leave it through
         * the type that holds the parameterised reference -- that is what
         * get_textual_parent_type() is for.  It is only sound where the
         * parameterised type puts nothing structural around the parameter.
         * X.420's
         *
         *   ENCRYPTED{ToBeEnciphered} ::= OCTET STRING
         *     (CONSTRAINED BY {-- ... -- ToBeEnciphered})
         *
         * mentions its parameter in a user-defined constraint and nowhere
         * else, so the open type stays where it was written and PKCS7's
         * `{PKCS7ContentTable}{@.contentType}' means what it says.  A
         * SEQUENCE-shaped wrapper holds the parameter one level deeper, where
         * X.683's substitution would want one more dot -- and, more to the
         * point, no code is generated to descend into an instance looking for
         * an open type, so accepting it would leave the open type undecoded
         * with nothing said.  Refuse it instead, and say which it is. */
        if(!my_type->get_parent_type() && my_type->get_pard_parent_type()) {
          Type *inst=my_type->get_pard_parent_type()->get_type_refd_last();
          Type::typetype_t it=inst?inst->get_typetype():Type::T_UNDEF;
          if(inst && (inst->is_secho() || it==Type::T_SEQOF || it==Type::T_SETOF
                      || it==Type::T_SEQ_T || it==Type::T_SET_T
                      || it==Type::T_CHOICE_T)) {
            my_type->error("Invalid use of ComponentRelationConstraint:"
                           " the parameterized type `%s' puts the parameter"
                           " inside a constructed type, so the components the"
                           " @-notation names are not where it is written",
                           inst->get_fullname().c_str());
            return;
          }
        }
        // search for the outermost textually enclosing seq, set or choice
        Type *outermostparent=0;
        Type *t_type=my_type;
        do {
          if(t_type->is_secho())
            outermostparent=t_type;
        } while((t_type=t_type->get_textual_parent_type()));
        if(!outermostparent) {
          my_type->error("Invalid use of ComponentRelationConstraint"
                         " (cannot determine parent type)");
          return;
        }
        outermostparent->set_opentype_outermost();
        // set has_opentypes for enclosing types
        t_type=my_type;
        do {
          t_type=t_type->get_textual_parent_type();
          t_type->set_has_opentypes();
        } while(t_type!=outermostparent);
        // checking of atnotations
        for(size_t i=0; i<ans->get_nof_ans(); i++) {
          AtNotation *an=ans->get_an_byIndex(i);
          Type *parent = NULL;
          if(an->get_levels()==0) parent=outermostparent;
          else {
            // start at the innermost textually enclosing SEQ or SET
            parent=my_type;
            do {
              parent = parent->get_textual_parent_type();
              if (parent->get_typetype() == Common::Type::T_SEQ_A ||
                  parent->get_typetype() == Common::Type::T_SET_A) {
                break;
              }
              // handling the special case, when "@." is used from
              // a structured type other than SEQ or SET
              if(an->get_levels()==1) an->set_correction_needed();
            } while (parent != outermostparent);
            // ... then move up one level in the structure hierarchy for each "." after "@."
            for(int level=an->get_levels(); level>1; level--) {
              parent=parent->get_textual_parent_type();
              if(!parent) {
                my_type->error("Too many dots. This component has only"
                               " %d parents.", an->get_levels()-level);
                return;
              } // ! parent
            } // for level
          } // not the outermost
          t_type=parent;
          an->set_firstcomp(parent);
          // component identifiers... do they exist?
          FieldName* cids=an->get_cids();
          for(size_t j=0; j<cids->get_nof_fields(); j++) {
            if(!t_type->is_secho()) {
              my_type->error("Type `%s' is not a SEQUENCE, SET or CHOICE"
                             " type.", t_type->get_fullname().c_str());
              return;
            } // ! secho
            const Identifier *id=cids->get_field_byIndex(j);
            if(!t_type->has_comp_withName(*id)) {
              my_type->error("Type `%s' has no component with name `%s'.",
                             t_type->get_fullname().c_str(),
                             id->get_dispname().c_str());
              return;
            } // no component with that name
            t_type=t_type->get_comp_byName(*id)->get_type();
          } // for j
          an->set_lastcomp(t_type);
          /* check if the referenced component is constrained by the
           * same objectset... */
          ok=false;
          do {
            // t_type->chk_constraints();
            Constraints *t_cons=t_type->get_constraints();
            if(!t_cons) break;
            t_cons->chk_table();
            const TableConstraint *t_tc=dynamic_cast<const TableConstraint*>
              (t_cons->get_tableconstraint());
            if(!t_tc) break;
            Type *t_ocft=t_tc->consdtype;
            if(t_ocft->get_typetype()!=Type::T_OCFT) break;
            an->set_oc_fieldname(t_ocft->get_oc_fieldname());
            // is the same objectset?
            if(t_tc->os->get_refd_last()!=os->get_refd_last()) break;
            ok=true;
          } while(false);
          if(!ok) {
            my_type->error
              ("The referenced components must be value (set) fields"
               " constrained by the same objectset"
               " as the referencing component");
            return;
          }
        } // for i
          // well, the atnotations seems to be ok, let's produce the
          // alternatives for the opentype
        Type *t_ot=consdtype; // opentype
        DEBUG(1, "Adding alternatives to open type `%s'",
              t_ot->get_fullname().c_str());
        /* Even if the object set turns out to hold nothing this open type is
         * no longer an unconstrained one: something said what it may hold. */
        if(t_ot->get_typetype()==Type::T_OPENTYPE)
          t_ot->set_opentype_constrained();
        if (os->get_refd_last()->is_extensible()) {
          /* X.682: the extension marker says the object set may hold objects
           * that are not listed, so the alternatives below are not all the
           * open type can hold. */
          t_ot->set_opentype_extensible();
        }
        /* The objects the last field is looked up in.  With a
         * multi-component field name they are not the objects of the
         * constraining set: that set is of the class at the head, and each
         * step of the path reaches further objects through an object or
         * object set field.  X.501 writes
         * `OPERATIONAL-BINDING.&both.&EstablishParam({OpBindingSet}{@bindingType})',
         * where OpBindingSet holds OPERATIONAL-BINDING objects, &both is an
         * OP-BIND-ROLE object field, and &EstablishParam belongs to
         * OP-BIND-ROLE. */
        vector<Obj_defn> t_objs_v;
        Objects *objs=os->get_refd_last()->get_objs();
        FieldName *t_path=get_effective_fieldpath();
        for(size_t i=0; i<objs->get_nof_objs(); i++)
          collect_objects_along_fieldpath
            (objs->get_obj_byIndex(i)->get_refd_last(), t_path, t_objs_v);
        for(size_t i=0; i<t_objs_v.size(); i++) {
          Obj_defn *obj=t_objs_v[i];
          if(!obj->has_fs_withName_dflt(*oc_fieldname))
            continue;
          t_type=dynamic_cast<Type*>
            (obj->get_setting_byName_dflt(*oc_fieldname));
          /* An object reached along the field path may have a field of this
           * name that is not a type at all -- the path leads wherever the
           * objects lead, and only the class at its end is known to have a
           * type field here. */
          if(!t_type) continue;
	  bool is_strange;
	  const Common::Identifier& altname = t_type->get_otaltname(is_strange);
          if(!t_ot->has_comp_withName(altname)) {
            Type * otype = new Type(Type::T_REFDSPEC, t_type);
            otype->set_my_scope(t_type->get_my_scope());
            otype->set_genname(t_type->get_genname_own());
            t_ot->add_comp(new CompField(altname.clone(),
					 otype));
	    const char *dispname_str = altname.get_dispname().c_str();
	    DEBUG(2, "Alternative `%s' added", dispname_str);
	    if (is_strange)
	      t_ot->warning("Strange alternative name (`%s') was added to "
		"open type `%s'", dispname_str, t_ot->get_fullname().c_str());
          } // t_ot ! has the type
        } // for i (objs)
        t_objs_v.clear();
        t_ot->set_fullname(t_ot->get_fullname());
        t_ot->chk();
      } // if ans
    } // opentype check

    // this cannot be inside another constraint
    if (my_parent) {
      error("Table constraint cannot be inside a %s", my_parent->get_name());
    }

  } // member function

  OC_defn *TableConstraint::get_os_governor() const
  {
    /* With a single-component field name the object set is of the class the
     * field belongs to, and there is nothing to decide.
     *
     * With a multi-component one, published text supplies either -- X.832
     * writes both in one module.  A set of objects of the class at the head,
     * which the field path is then walked from:
     *
     *   SECURITY-EXCHANGE.&SE-Items.&itemId({ValidSEs}{@seIdentifier})
     *
     * or a set that already holds objects of the last field's class, reached
     * by the caller:
     *
     *   SECURITY-EXCHANGE.&SE-Items.&itemId({ValidSEs.&SE-Items})
     *
     * so the set itself says which of the two classes to check it against.
     * Where it cannot say -- an element built from an object set field does
     * not resolve to a governed set this early, and that is the second shape
     * above -- the class the last field belongs to is the answer, which is
     * also what Titan has always assumed. */
    OC_defn *t_head=consdtype->get_oc_head();
    OC_defn *t_inner=consdtype->get_my_oc();
    if(!t_head || t_head==t_inner) return t_inner;
    OC_defn *t_elem=os->get_refd_last()->get_element_governor();
    return (t_elem==0 || t_elem==t_inner) ? t_inner : t_head;
  }

  FieldName *TableConstraint::get_effective_fieldpath() const
  {
    if(consdtype->get_typetype()!=Type::T_OPENTYPE
       && consdtype->get_typetype()!=Type::T_OCFT) return 0;
    return get_os_governor()==consdtype->get_oc_head()
      ? consdtype->get_oc_fieldpath() : 0;
  }

  void TableConstraint::parse_blocks()
  {
    if(block_os) {
      if(block_ans) { // ComponentRelationConstraint
        Node *node=block_os->parse(KW_Block_DefinedObjectSetBlock);
        os=dynamic_cast<ObjectSet*>(node);
        delete block_os; block_os=0;
        node=block_ans->parse(KW_Block_AtNotationList);
        ans=dynamic_cast<AtNotations*>(node);
        delete block_ans; block_ans=0;
        if(!ans)
          /* syntax error */
          ans=new AtNotations();
      }
      else { // SimpleTableConstraint
        Node *node=block_os->parse(KW_Block_ObjectSetSpec);
        os=dynamic_cast<ObjectSet*>(node);
        delete block_os; block_os=0;
      }
      if(!os) {
        /* syntax error */
        os=new OS_defn();
      }
    }
  }

} // namespace Asn

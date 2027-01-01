# osimot-titan

An unofficial fork of Eclipse Titan [titan.core](https://gitlab.eclipse.org/eclipse/titan/titan.core),
branched at tag **11.2.1** (`72277bcc`, 5 August 2026). Not an Eclipse Foundation
artefact, and not endorsed by or affiliated with the Titan project. Upstream history
and release tags are present; upstream's own README follows below unchanged.

It exists so that the osimot OSI conformance suite can build an ASN.1 compiler that accepts published ITU text, rather than narrowing
the text to suit the compiler. `main` is 11.2.1 plus the commits listed here. This is a
working and build tree; patches for submission upstream are prepared separately.

## What is changed

Twenty-five fixes, all in the ASN.1 front end and its code generator. Every one was found
by compiling published ITU text and reading what the compiler said; each has acceptance
cases, and each is also an [issue](../../issues) carrying its own validation.

**Notation Titan did not implement.** X.681 clause 9.6 FixedTypeValueSetFieldSpec
(`&InvokePriority Priority OPTIONAL`, in X.880 and CMIP) and clause 9.9
VariableTypeValueFieldSpec (`&absent &Type OPTIONAL`, which X.411's whole extension
mechanism is built on); the X.680 open type value notation `Type : Value`, so that
`DEFAULT NULL:NULL` is no longer a syntax error; `INSTANCE OF` (X.681 Annex C.1),
commented out of the grammar since 2015; X.681 clause 12.3 `EXCEPT` in an object set.

**Over-strict checks.** X.681 12.4 forbids two *different* objects at one identifier, not
one object reached twice through overlapping unions; X.682 object set extensibility was
parsed and discarded, closing open types that are open; a table constraint on a
multi-component field name takes its object set from the class at the head of the path.

**Scope and naming.** Components were named one at a time and checked immediately, so a
reference chain back into the same type found it nameless; `COMPONENTS OF` resolved its
copies in the copying module, and a copy of a copy was re-scoped again; a parameterised
type's instance was scoped after its parameters were checked; a component relation
constraint written in an actual parameter could not reach the SEQUENCE its `@`-notation
names.

**Aborts.** Four unimplemented `clone()` methods, each a `FATAL_ERROR` reachable from
twelve lines of ASN.1; a null dereference the equivalent code path already guarded; a SET
whose components share a tag, diagnosed and then aborted on; an alphabet constraint over
values another diagnostic had already rejected; `chk_oer()` on a nameless type.

**Generated code.** Six faults that an error count cannot see, which matter because the
generated code is the only part that reaches the wire:

- A component copied by `COMPONENTS OF` across a module boundary generated its class
  where it was copied *to*. Which module got the class depended on the order the modules
  were named in, and neither order compiled.
- A CHOICE that is the outermost type enclosing an open type declared two of its BER error
  contexts under one name, so **no module defining ACSE could be compiled at all**.
- An open type that no table constraint reaches was generated as a union with no
  alternatives. That compiles, reports nothing, holds no value and decodes no encoding, so
  ISO 8823's `single-ASN1-type` could be neither sent nor read -- and a connect-accept
  PPDU from an ordinary stack would not decode.
- A module's `#include` list was built from its IMPORTS clause alone, but an open type's
  alternatives are the types of the objects in the constraining object set, which may come
  from modules it never imports. The header named namespaces it had not declared, so
  whether it compiled depended on which translation unit reached it first.
- An open type under a multi-component field path took every value it switches on from the
  object at the head of the path, so a field of the object the path *reaches* was looked
  for on the wrong object. That reported a missing field during code generation -- a
  diagnostic the checking phase had not raised and code generation has no business raising
  -- and then dereferenced the nothing the failed lookup returned.
- Generating a parameterised object's value field, the compiler asked the referenced
  assignment for its type to learn whether it is `ADDRESS`. Inside a parameterised object
  that assignment can be the formal parameter, which is an object and not a type, so the
  question reported an error and answered nothing -- which was then dereferenced.

The last two are why a complete X.400 plus X.500 closure produced no generated code at all
until now: it reported a semantic fault during generation and then crashed. With them it
generates 67 modules that compile with no C++ error, which is the widest generated-code
check in this tree.

### Measured

Stock 11.2.1 against this tree, over pristine ITU modules with no module patch applied:

- An **X.400 plus X.500 closure**, which aborted in every build before this work and
  stood at 26 errors partway through it, reports **2** -- both a defect in X.420's
  published text, where one OBJECT IDENTIFIER is appended to another.
- A sweep of **281 vendored ITU editions**, each compiled as its own closure: `FATAL_ERROR`
  aborts fall from **40 to 3**, and no edition regresses.
- Titan's own `regression_test`, 80 directories: **unchanged**.
- Generated code, over the 13 editions that report no errors. Stock generates **no code at
  all** for 4 of them, because it rejects the text (`ietf/rfc2459`, `itu/x510-2020` and
  both X.880 editions), so those cannot be compared with it; one more,
  `itu/x1080.2-2021`, generates nothing in either, because it is one of the 3 remaining
  aborts above and reports no errors before it dies. Of the 8 that both compilers
  generate, **6 are byte-identical** to stock banner aside and the 2 that differ do so in
  one way only -- the empty union above, replaced by ASN.1's ANY.
- The whole of `itu/x510-2020` went from generated code that would not build, 189 C++
  errors, to 0.
- End to end: an OSI upper-layer association -- RFC 1006/TP0, ISO 8327 session, ISO 8823
  presentation and ISO 8650 ACSE, every module compiled from published text -- is
  established against a real stack and yields a conformance verdict. None of it built
  before.

What remains unfixed is in the [issues](../../issues).

## Building the compiler

    make -C common && make -C compiler2    # common first: compiler2 needs pattern_p.hh

`compiler2/compiler` is the ASN.1/TTCN-3 compiler. Note that upstream's makefiles carry
no header dependency rules, so `make clean` is required after changing any `.hh` --
incremental builds silently relink stale objects.

---

# titan.core

TTCN-3 is a standardized, modular language specifically designed for testing.
Eclipse Titan offers a free and open source (FOSS) compiler both for TTCN-3 and for
ASN.1 (Abstract Syntax Notation One).

# Standards page (also including downloadable code):

* http://www.ttcn-3.org/

# Main project page:

* https://projects.eclipse.org/projects/tools.titan

# Community forum:

* https://www.eclipse.org/forums/index.php/f/297/

# Issue tracker

* Bugzilla bugs have been migrated to the gitlab repository as issues: https://gitlab.eclipse.org/eclipse/titan/titan.core/-/issues

* The old (arcived) Bugzilla bugs: https://bugs.eclipse.org/bugs/buglist.cgi?field0-0-0=product&field0-0-1=component&list_id=15328562&order=changeddate%2Cbug_status%20DESC%2Creporter%20DESC%2Ccomponent%2Cassigned_to%2Cpriority%2Cbug_severity&query_based_on=&query_format=advanced&type0-0-0=substring&type0-0-1=substring&value0-0-0=Titan&value0-0-1=Titan

# Openhub page:

* https://www.openhub.net/p/eclipse_titan/


## Introductory video of a presentation about Titan held at EclipseCon 2014:
* https://www.youtube.com/watch?v=2knzZuwzn-Y.

## Titan Datasheet on polarsys.org:
https://polarsys.org/sites/default/files/custom_uploads/TITAN%20Datasheet%20A4%202.1.pdf

## Ericsson TTCN-3 Course, Presentation material
https://www.eclipse.org/downloads/download.php?file=/titan/TTCN3_Course_PartI_EclipseLicensed.pdf

## Ericsson TTCN-3 Course, Presentation material, part II (Titan specifics)
https://www.eclipse.org/downloads/download.php?file=/titan/TTCN3_Course_PartII_EclipseLicensed.pdf


## Binaries for a number of Linux platforms can be downloaded from:

* https://projects.eclipse.org/projects/tools.titan/downloads

# Contributing:

* https://gitlab.eclipse.org/eclipse/titan/titan.core/-/blob/master/CONTRIBUTING.md

# Related products:

## Eclipse IDE plug-ins (Designer, Executor, LogViewer, Titanium):

Source code:

* https://gitlab.eclipse.org/eclipse/titan/titan.EclipsePlug-ins

Compressed update site and SHA512 checksum:

* https://projects.eclipse.org/projects/tools.titan/downloads

## VS Code and Theia extension

* https://gitlab.eclipse.org/eclipse/titan/titan.vs-code-extension

## Language Server

* https://gitlab.eclipse.org/eclipse/titan/titan.language-server

## Test Ports:

* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.Common_Components.Abstract_Socket
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.Common_Components.Socket-API
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.GPIO
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.HTTPmsg
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.IPL4asp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.LANL2asp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.LDAPasp_RFC4511
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.LDAPmsg
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.MTP3asp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.PCAPasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.PIPEasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SCTPasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.Serial
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SIPmsg
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SocketCANasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SQLasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SSHCLIENTasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.STDINOUTmsg
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.SUNRPCasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.TCPasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.TELNETasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.Thrift_TPG
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.UDPasp
* https://gitlab.eclipse.org/eclipse/titan/titan.TestPorts.UNIX_DOMAIN_SOCKETasp

## Protocol Modules:

* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29502_Nsmf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29503_Nudm_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29508_Nsmf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29509_Nausf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29510_Nnrf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29511_N5g_eir_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29512_Npcf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29514_Npcf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29518_Namf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29520_Nnwdaf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29571_CommonData_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29572_Nlmf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS29594_Nchf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.5G_system_TS32291_Nchf_v15
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.BSSAPP_v7.3.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.BSSGP_v13.0.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.BSSMAP_v11.2.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.CoAP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.COMMON
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DHCP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DHCPv6
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DIAMETER_ProtocolModule_Generator
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DNS
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DSS1_ETSI
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.DUA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.EAP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.FrameRelay
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.GCP_31r1
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.GRE
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.GTP_v13.5.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.GTPv2_v13.7.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.GTPv2_v15.2.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.H248_v2
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.HTTP2
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.HTTP2.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ICAP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ICMP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ICMPv6
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.IKEv2
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.IMAP_4rev1
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.IP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.IPsec
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ISUP_Q.762
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.IUA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.JSON_v07_2006
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.JSON_Web_Signature
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.L2TP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.LLC_v7.1.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.M2PA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.M2UA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.M3UA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.MIME
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.MobileL3_v13.4.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.MongoDB
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.MSRP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.MQTT
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.NAS_EPS_15.2.0.1
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.NDP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.NS_v7.3.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.NTAF
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.OPC_UA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.PFCP_v15.1.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.PPP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ProtoBuff
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.RADIUS_ProtocolModule_Generator
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.ROSE
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.RTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.RTSP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SCTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SDP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SGsAP_13.2.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SMPP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SMTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SNDCP_v7.0.0
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SNMP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SRTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.STOMP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.STUN
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.STUN_RFC5389
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.SUA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.TCP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.TLS
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.UDP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.V5
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.WebSocket
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.WTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.XML_RPC
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.XMPP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolModules.XTDP

## Protocol Emulations

* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolEmulations.M3UA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolEmulations.SCCP
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolEmulations.SUA
* https://gitlab.eclipse.org/eclipse/titan/titan.ProtocolEmulations.SCTP

## Libraries:

* https://gitlab.eclipse.org/eclipse/titan/titan.Libraries.CLL
* https://gitlab.eclipse.org/eclipse/titan/titan.Libraries.ServiceFramework
* https://gitlab.eclipse.org/eclipse/titan/titan.Libraries.TCCUsefulFunctions
* https://gitlab.eclipse.org/eclipse/titan/titan.Libraries.TLS
* https://gitlab.eclipse.org/eclipse/titan/titan.Libraries.Web_GUI

## Application Libraries:

* https://gitlab.eclipse.org/eclipse/titan/titan.ApplicationLibraries.CoAP
* https://gitlab.eclipse.org/eclipse/titan/titan.ApplicationLibraries.HTTP
* https://gitlab.eclipse.org/eclipse/titan/titan.ApplicationLibraries.LWM2M
* https://gitlab.eclipse.org/eclipse/titan/titan.ApplicationLibraries.MBT
* https://gitlab.eclipse.org/eclipse/titan/titan.ApplicationLibraries.MQTT

## Applications:

* https://gitlab.eclipse.org/eclipse/titan/titan.Applications.IoT_Functiontest_Framework
* https://gitlab.eclipse.org/eclipse/titan/titan.Applications.IoT_Loadtest_Framework
* https://gitlab.eclipse.org/eclipse/titan/titan.Applications.RIoT

## Servers

* https://gitlab.eclipse.org/eclipse/titan/titan.Servers.GTP_Tunnel_Daemon
* https://gitlab.eclipse.org/eclipse/titan/titan.Servers.IP_Daemon_Dynamic
* https://gitlab.eclipse.org/eclipse/titan/titan.Servers.SCTP_Daemon_Dynamic

## Standard collections:

* https://gitlab.eclipse.org/eclipse/titan/titan.ObjectOriented.StandardCollections

## Miscellaneous projects:

* https://gitlab.eclipse.org/eclipse/titan/titan.misc
(VSBOT, SIP_ETSI, DIAMETER_Rx_ETSI, CoAP Conformance test cases, CoAP and MQTT protocol modules for IOT-moved to Eclipse git, more to come...)


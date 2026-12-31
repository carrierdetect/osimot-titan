# osimot-titan

An unofficial fork of Eclipse Titan [titan.core](https://gitlab.eclipse.org/eclipse/titan/titan.core),
branched at tag **11.2.1** (`72277bcc`, 5 August 2026). Not an Eclipse Foundation
artefact, and not endorsed by or affiliated with the Titan project. Upstream history
and release tags are present; upstream's own README follows below unchanged.

It exists so that the osimot OSI conformance suite can build an ASN.1 compiler that accepts published ITU text, rather than narrowing
the text to suit the compiler. `main` is 11.2.1 plus the commits listed here. This is a
working and build tree; patches for submission upstream are prepared separately.

## What is changed

- **X.681 clause 9.6 FixedTypeValueSetFieldSpec**, which Titan has never implemented:
  `&InvokePriority Priority OPTIONAL` (X.880, CMIP), `&AdditionalASEs OBJECT IDENTIFIER
  OPTIONAL` (Q.775, X.501, X.894), `&Rules MATCHING-RULE.&id` (X.501, 1997 to 2019).
- **A null dereference in `OS_refd::get_refd()`**, where the equivalent object path
  already guarded the identical call. Unreachable until something could produce a value
  set field; with a producer, Titan's own test corpus segfaults.
- **Component naming order in `CTs_EE_CTs::chk()`**: components were named one at a time
  and each checked straight away, so a reference chain that comes back into a later
  component of the same type -- X.501's `AttributeTypeAndDistinguishedValue` through
  `SupportedAttributes` -- found it nameless and aborted with `genname is not set`.
  Every X.500 edition aborted on this.
- **X.681 clause 9.9 VariableTypeValueFieldSpec**, also never implemented: `&absent
  &Type OPTIONAL`, the field whose type is whatever the object gives for another field of
  the same class. X.411's `EXTENSION` class is built on it -- 40 objects, 13 using `IF
  ABSENT` -- and did not parse at all; so is X.501's `CONTEXT` from 2005 on.
- **The X.680 open type value notation**, `Type : Value`, which Titan parsed in no form
  outside an exception specification: `DEFAULT NULL:NULL`, as X.411 and X.420 write the
  default of an extension field's value component, was a syntax error.
- **Four unimplemented clones**, `CT_reg`, `ExtAndExc`, `ExtAdds` and `ExtAddGrp`, each
  a `FATAL_ERROR`. `COMPONENTS OF` clones the components of the type it expands, so a
  component whose type is an inline SEQUENCE aborted the compiler, in 8.2.0 as in
  11.2.1. Twelve lines of ASN.1 reproduce it.

Measured on clean builds, stock 11.2.1 against this tree, over pristine ITU modules with
no module patch applied: ROSE 1994 3 errors to 0, RTSE+ROSE 3 to 0, CMIP 75 to 0, the
X.500 1997 closure 13 to 11. A sweep of 281 vendored editions improves 5 and regresses
none, and its `FATAL_ERROR` aborts fall from 40 to 31, every one of the nine from an
edition that now runs to the end. An X.500 1997 closure of 43 modules aborted in 8.2.0,
in stock 11.2.1 and in this tree before these fixes, and now completes. Titan's own
`regression_test`, 357 modules, is identical: 114 errors, 0 crashes. Generated code for
X.880 ROSE is byte-identical apart from the version banner. A wrong-typed setting is
still refused.

A 78-module X.400 plus X.500 closure, which aborted in every build before this work,
reports **26 errors**, and all 26 are one finding: X.411's extension object sets are
extensible and in several cases empty, Titan discards the extension marker of an object
set, and so it refuses `DEFAULT NULL:NULL` as naming a type the known objects do not
supply. An extensible object set does not close an open type, so the published text is
right and the compiler is over-strict; the fix changes the shape of the generated union,
which is why it is written up in [issue 18](../../issues/18) rather than done.

What remains unfixed -- that, `INSTANCE OF`, and the aborts that now lead the corpus,
`map::add(): key already exists` in 29 editions among them -- is in the
[issues](../../issues).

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


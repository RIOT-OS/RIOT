---
title: Standards Based Application Development
lastUpdated: 2019-12-02
---

The IETF and other organizations  provide open standards for application development on constrained devices. RIOT creates and assembles implementations of these standards. The table below gives an overview of what is available, including links into RIOT's documentation to learn more.

| Standard  | Implementation Notes |
| --------- | -------------------- |
| [CoAP](http://coap.technology/)  | CoAP is an HTTP-like application protocol. See the [information page](/wiki_archive/design/coap/) to learn about RIOT's nanocoap and gcoap interfaces. |
| [Resource Directory](https://tools.ietf.org/html/draft-ietf-core-resource-directory-23)  | RD is a mechanism to publish and find resources provided by a server. See the documentation for the [simple](http://doc.riot-os.org/group__net__rdcli__simple.html) and [full](http://doc.riot-os.org/group__net__rdcli.html) client implementations, as well as example apps for each ([simple](https://github.com/RIOT-OS/RIOT/tree/master/examples/rdcli_simple), [full](https://github.com/RIOT-OS/RIOT/tree/master/examples/rdcli)).  |
| [CBOR](http://cbor.io/)  | CBOR is a binary, JSON-like data encoding. RIOT packages the [cn-cbor](http://doc.riot-os.org/group__pkg__cn-cbor.html) and [NanoCBOR](http://doc.riot-os.org/group__pkg__nanocbor.html) libraries. |
| [LwM2M](https://www.omaspecworks.org/what-is-oma-specworks/iot/lightweight-m2m-lwm2m/) | LwM2M is a device management protocol from OMA. RIOT has packaged the Eclipse project's [Wakaama](http://doc.riot-os.org/group__pkg__wakaama.html) library. See the [example](https://github.com/RIOT-OS/RIOT/tree/master/examples/wakaama). |
| [Link Format](https://tools.ietf.org/html/rfc6690) | A text format to describe the resources available on a constrained node as a target URI and qualifying attributes like resource type. Used by Resource Directory and LwM2M. See the [encoder/decoder documentation](http://doc.riot-os.org/group__sys__clif.html). |

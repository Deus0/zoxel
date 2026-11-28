// tst: network_ip_endpoints, IPv4 address and port helpers every UDP endpoint uses
//  - byte4 <-> sockaddr_in round trips, and the endpoint text with a five digit port
//  - pure: no sockets and no world state
//  - run: bash bsh/tst.sh network_ip_endpoints
byte zox_tst_network_ip_endpoints_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_network_ip_endpoints_check(ecs* world) {
    (void) world;
    const byte4 loopback = { 127, 0, 0, 1 };
    const ushort port = 12345;
    struct sockaddr_in address = byte4_to_ip(loopback, port);
    zox_tst_check(address.sin_family == AF_INET, "byte4_to_ip left family [%i], expected AF_INET", (int) address.sin_family);
    zox_tst_check(ntohs(address.sin_port) == port, "byte4_to_ip port [%u], expected [%u]",
        (uint) ntohs(address.sin_port), (uint) port);
    ushort decoded_port = 0;
    byte4 decoded_ip = sockaddr_to_byte4(address, &decoded_port);
    zox_tst_check(byte4_equals(decoded_ip, loopback), "sockaddr_to_byte4 got [%i.%i.%i.%i], expected [127.0.0.1]",
        decoded_ip.x, decoded_ip.y, decoded_ip.z, decoded_ip.w);
    zox_tst_check(decoded_port == port, "sockaddr_to_byte4 port [%u], expected [%u]", (uint) decoded_port, (uint) port);
    struct sockaddr_in from_string = string_to_ip("127.0.0.1", port);
    zox_tst_check(from_string.sin_addr.s_addr == address.sin_addr.s_addr, "string_to_ip and byte4_to_ip disagree on loopback");
    // every octet different, so a byte order mistake can't hide behind loopback's zeros
    const byte4 lan = { 192, 168, 7, 20 };
    struct sockaddr_in lan_address = byte4_to_ip(lan, port);
    zox_tst_check(lan_address.sin_addr.s_addr == string_to_ip("192.168.7.20", port).sin_addr.s_addr,
        "byte4_to_ip and string_to_ip disagree on [192.168.7.20]");
    ushort lan_port = 0;
    const byte4 lan_decoded = sockaddr_to_byte4(lan_address, &lan_port);
    zox_tst_check(byte4_equals(lan_decoded, lan), "sockaddr_to_byte4 got [%i.%i.%i.%i], expected [192.168.7.20]",
        lan_decoded.x, lan_decoded.y, lan_decoded.z, lan_decoded.w);
    char* endpoint = ip4_to_string(address);
    zox_tst_check(endpoint && strcmp(endpoint, "127.0.0.1:12345") == 0, "endpoint [%s], expected [127.0.0.1:12345]",
        endpoint ? endpoint : "(null)");
    free(endpoint);
    struct sockaddr_in high_port = byte4_to_ip(loopback, 65535);
    char* high_endpoint = ip4_to_string(high_port);
    zox_tst_check(high_endpoint && strcmp(high_endpoint, "127.0.0.1:65535") == 0,
        "five digit endpoint [%s], expected [127.0.0.1:65535]", high_endpoint ? high_endpoint : "(null)");
    free(high_endpoint);
}

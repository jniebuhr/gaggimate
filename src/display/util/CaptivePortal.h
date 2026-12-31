#ifndef CAPTIVEPORTAL_H
#define CAPTIVEPORTAL_H

#include <cstring>
#include <strings.h>

// The access point's DNS sends every name to the display. An IP address, a bare name and a .local name are the display's
// own; any other host is a phone looking for the internet.
inline bool isForeignHost(const char *host) {
    if (host[0] == '[') // an IPv6 address
        return false;
    size_t length = strcspn(host, ":");        // without the port
    if (length > 0 && host[length - 1] == '.') // the DNS root, as in "gaggimate.local."
        length--;
    if (strspn(host, "0123456789.") >= length || memchr(host, '.', length) == nullptr)
        return false;
    constexpr char LOCAL[] = ".local";
    constexpr size_t LOCAL_LENGTH = sizeof(LOCAL) - 1;
    return length < LOCAL_LENGTH || strncasecmp(host + length - LOCAL_LENGTH, LOCAL, LOCAL_LENGTH) != 0;
}

#endif // CAPTIVEPORTAL_H

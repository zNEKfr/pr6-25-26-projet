#include <stdint.h>
#include <string.h>

struct Groupe {
    char name[100];
    uint16_t id;
    uint16_t port;
    uint8_t addrmulti[16]; // ipv6 sur 16 octets
}; 

// getter setter
uint16_t getid(const struct Groupe *a);
void setid(struct Groupe *a, uint16_t id);


uint16_t getport(const struct Groupe *a);
void setport(struct Groupe *a, uint16_t port);

const char* getname(const struct Groupe *a);
void setname(struct Groupe *a, const char *new_name);
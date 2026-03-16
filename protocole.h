#include <stdint.h>
//les codes (codereq)
#define REQ_INSCRIPTION 1
#define REP_INSCRIPTION 2

struct inscription {
    uint16_t codereq;
    uint16_t zeros;
    char nom[10];//pseudo
    char cle[113]; //cle publique
    uint16_t port_udp; 
};

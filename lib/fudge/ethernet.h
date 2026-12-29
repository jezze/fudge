#define ETHERNET_ADDRESSSIZE            6

struct ethernet_state
{

    unsigned char address[ETHERNET_ADDRESSSIZE];
    unsigned int connected;

};

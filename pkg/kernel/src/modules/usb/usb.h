#define USB_BUS                         0x0005
#define USB_REQUEST_OUT                 0x00
#define USB_REQUEST_IN                  0x80
#define USB_REQUEST_STANDARD            0x00
#define USB_REQUEST_CLASS               0x20
#define USB_REQUEST_DEVICE              0x00
#define USB_REQUEST_INTERFACE           0x01
#define USB_REQUEST_ENDPOINT            0x02

unsigned int usb_getclass(unsigned int id);
unsigned int usb_getsubclass(unsigned int id);
unsigned int usb_getprotocol(unsigned int id);
unsigned int usb_getinterface(unsigned int id);
unsigned int usb_getreportlength(unsigned int id);
unsigned int usb_control(unsigned int id, unsigned char type, unsigned char request, unsigned short value, unsigned short index, unsigned short length, void *data);
unsigned int usb_listen(unsigned int id, void (*callback)(unsigned int id, void *data, unsigned int count));
unsigned int usb_bulk(unsigned int id, unsigned int in, void *data, unsigned int count);
unsigned int usb_resetbulk(unsigned int id);
unsigned int usb_listenbulk(unsigned int id, void (*callback)(unsigned int id, void *data, unsigned int count));
void usb_unlisten(unsigned int id);
void usb_unlistenbulk(unsigned int id);

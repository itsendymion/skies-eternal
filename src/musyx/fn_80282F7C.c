typedef unsigned char MusyxU8;

MusyxU8 fn_80282F7C(int controller_wide)
{ MusyxU8 controller = (MusyxU8)controller_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (controller) {
    case 0x80:
        controller = 0x80;
        break;
    case 0x81:
        controller = 0x82;
        break;
    case 0x82:
        controller = 0xA0;
        break;
    case 0x83:
        controller = 0xA1;
        break;
    case 0x84:
        controller = 0x83;
        break;
    case 0x85:
        controller = 0x84;
        break;
    case 0x86:
        controller = 0xA2;
        break;
    case 0x87:
        controller = 0xA3;
        break;
    case 0x88:
        controller = 0xA4;
        break;
    }
    return controller;
}

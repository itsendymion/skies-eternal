typedef unsigned char MusyxU8;
typedef unsigned int MusyxU32;
typedef void (*MusyxAuxCallback)(void);

typedef struct MusyxItdDefault {
    MusyxU8 music;
    MusyxU8 effects;
} MusyxItdDefault;

extern MusyxAuxCallback lbl_8032BD7C[];
extern MusyxAuxCallback lbl_8032BDBC[];
extern MusyxItdDefault lbl_8032BDDC[];
extern MusyxU8 lbl_80347C9C[8];
extern MusyxU8 lbl_80347C8C[8];

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80283FC8(MusyxU8 studio,
                        MusyxU32 isMaster,
                        MusyxU32 studioType);

void fn_8026E0FC(int studio_wide,
                 MusyxU32 isMaster,
                 MusyxU32 studioType)
{ MusyxU8 studio = (MusyxU8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_80285544();
    lbl_8032BD7C[studio] = 0;
    lbl_8032BDBC[studio] = 0;
    lbl_80347C9C[studio] = 0xFF;
    lbl_80347C8C[studio] = 0xFF;
    lbl_8032BDDC[studio].effects = 0;
    lbl_8032BDDC[studio].music = 0;
    fn_80283FC8(studio, isMaster, studioType);
    fn_8028550C();
}

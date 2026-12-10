typedef unsigned char MusyxU8;
typedef unsigned int MusyxU32;
typedef void (*MusyxAuxCallback)(void);

extern MusyxAuxCallback lbl_8032BD7C[];
extern void *lbl_8032BD5C[];
extern MusyxAuxCallback lbl_8032BDBC[];
extern void *lbl_8032BD9C[];

extern MusyxU8 lbl_80347C9C[8];
extern MusyxU8 lbl_80347C94[8];
extern MusyxU8 lbl_80347C8C[8];
extern MusyxU8 lbl_80347C84[8];

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern MusyxU8 fn_80266878(MusyxU32 sequenceId);
extern void fn_80283FA0(int studio,
                        MusyxAuxCallback auxA,
                        void *userA,
                        MusyxAuxCallback auxB,
                        void *userB);

void fn_8026DFA4(int studio_wide,
                 MusyxAuxCallback auxA,
                 void *userA,
                 int midiA_wide,
                 MusyxU32 sequenceIdA,
                 MusyxAuxCallback auxB,
                 void *userB,
                 int midiB_wide,
                 MusyxU32 sequenceIdB)
{ MusyxU8 studio = (MusyxU8)studio_wide; MusyxU8 midiA = (MusyxU8)midiA_wide; MusyxU8 midiB = (MusyxU8)midiB_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_80285544();

    if (auxA != 0) {
        if ((lbl_80347C9C[studio] = midiA) != 0xFF) {
            lbl_80347C94[studio] = fn_80266878(sequenceIdA);
            lbl_8032BD7C[studio] = auxA;
            lbl_8032BD5C[studio] = userA;
        }
    } else {
        lbl_8032BD7C[studio] = 0;
        lbl_80347C9C[studio] = 0xFF;
    }

    if (auxB != 0) {
        if ((lbl_80347C8C[studio] = midiB) != 0xFF) {
            lbl_80347C84[studio] = fn_80266878(sequenceIdB);
            lbl_8032BDBC[studio] = auxB;
            lbl_8032BD9C[studio] = userB;
        }
    } else {
        lbl_8032BDBC[studio] = 0;
        lbl_80347C8C[studio] = 0xFF;
    }

    fn_80283FA0(studio, auxA, userA, auxB, userB);
    fn_8028550C();
}

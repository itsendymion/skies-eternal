typedef struct Fn802855E4Callbacks {
    void (*first)(void *);
    void (*second)(void *);
} Fn802855E4Callbacks;

extern Fn802855E4Callbacks lbl_80347DBC;

void fn_802855E4(void *arg0) {
    lbl_80347DBC.second(arg0);
}

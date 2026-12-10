typedef unsigned int u32;
extern u32 lbl_8032B388[];

extern int fn_8025A1A4(float value);

int fn_8028420C(u32 arg0) {
    return fn_8025A1A4((4096.0f * (float)arg0) / (float)lbl_8032B388[0]);
}

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_8026CF58(void *arg0, void *arg1, void *arg2, int arg3, int arg4);

void fn_8026DE58(void *arg0, void *arg1, void *arg2) {
    fn_80285544();
    fn_8026CF58(arg0, arg1, arg2, 0, -1);
    fn_8028550C();
}

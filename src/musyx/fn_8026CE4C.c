typedef unsigned char MusyxU8;

typedef struct MusyxSynthVoice MusyxSynthVoice;

extern void fn_80282204(int controller,
                        MusyxSynthVoice *destination,
                        MusyxSynthVoice *source);

void fn_8026CE4C(MusyxSynthVoice *destination, MusyxSynthVoice *source)
{
    fn_80282204(7, destination, source);
    fn_80282204(10, destination, source);
    fn_80282204(91, destination, source);
    fn_80282204(128, destination, source);
    fn_80282204(132, destination, source);
}

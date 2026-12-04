#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
char text[14];
volatile unsigned int word;
volatile float value;
void main(void) {
    ByteToStr(255, text); ShortToStr(-1, text); WordToStr(word, text);
    IntToStr(-17, text); LongToStr(-17, text); LongWordToStr(17, text);
    WordToStrWithZeros(word, text); IntToStrWithZeros(-3, text);
    LongToStrWithZeros(-15, text); LongIntToStrWithZeros(-17, text); LongWordToStrWithZeros(9, text);
    ByteToHex(255, text); ShortToHex(-1, text); WordToHex(word, text);
    IntToHex(-1, text); LongWordToHex(17, text); LongIntToHex(-1, text);
    Rtrim(text); Ltrim(text); word = StrToWord(text); word = (unsigned int)StrToInt(text);
    word = Dec2Bcd(12); word = Bcd2Dec(0x12); word = Dec2Bcd16(word); word = Bcd2Dec16(word);
    word = FloatToStr(value, text);
    while (1) { }
}

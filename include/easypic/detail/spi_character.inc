/* HD44780 common command and positioning operations. Included once per bus.
 * EP_CHAR(name) names private functions, EP_CHAR_BYTE emits one complete byte. */
static EP_STATE_OWNER void EP_CHAR(send)(unsigned char rs, unsigned char data) {
    EP_CHAR_RESERVE();
    EP_CHAR_BYTE(rs, data);
    if (!rs && (data == _LCD_CLEAR || data == _LCD_RETURN_HOME)) Delay_ms(2);
    else Delay_us(50);
}

static unsigned char EP_CHAR(position)(unsigned char row, unsigned char column) {
    unsigned char start;
    switch (row) {
    case 2: start = _LCD_SECOND_ROW; break;
    case 3: start = _LCD_THIRD_ROW; break;
    case 4: start = _LCD_FOURTH_ROW; break;
    default: start = _LCD_FIRST_ROW; break;
    }
    if (column) --column;
    return (unsigned char)(start + column);
}

static void EP_CHAR(text)(unsigned char row, unsigned char col, const char *text) {
    if (row) EP_CHAR(send)(0, EP_CHAR(position)(row, col));
    while (*text) EP_CHAR(send)(1, (unsigned char)*text++);
}
static void EP_CHAR(chr)(unsigned char row, unsigned char col, unsigned char c) {
    EP_CHAR(send)(0, EP_CHAR(position)(row, col));
    EP_CHAR(send)(1, c);
}
#undef EP_CHAR
#undef EP_CHAR_BYTE
#undef EP_CHAR_RESERVE

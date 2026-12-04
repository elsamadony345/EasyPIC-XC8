/* Integer formatting engine. args and format are local to each caller. */
    while (*format) {
        const char *start = format++;
        unsigned int width = 0, size = 0;
        unsigned char zero, extended, sign = 0;
        char code;
        if (*start != '%') { EP_FORMAT_CHAR(*start); continue; }
        if (*format == '%') { EP_FORMAT_CHAR(*format++); continue; }
        zero = *format == '0';
        while (*format >= '0' && *format <= '9') {
            width = (unsigned int)(width * 10u + (unsigned char)(*format++ - '0'));
        }
        extended = *format == 'l';
        if (extended) ++format;
        code = *format;
        if (code) ++format;
        if (!extended && (code == 's' || code == 'c')) {
            const char *text;
            char ch;
            if (code == 'c') {
                ch = (char)va_arg(args, int);
                text = &ch;
                size = 1;
            } else {
                text = va_arg(args, const char *);
                while (text[size]) ++size;
            }
            while (width > size) { EP_FORMAT_CHAR(' '); --width; }
            while (size) { EP_FORMAT_CHAR(*text++); --size; }
        } else if (code == 'u' || code == 'd' || (!extended && (code == 'x' || code == 'X'))) {
            uint32_t magnitude;
            char digits[10];
            if (code == 'd') {
                int32_t value;
                if (extended) value = (int32_t)va_arg(args, long);
                else value = (int16_t)va_arg(args, int);
                sign = value < 0;
                magnitude = sign ? (uint32_t)(0u - (uint32_t)value) : (uint32_t)value;
            } else if (extended) magnitude = (uint32_t)va_arg(args, unsigned long);
            else magnitude = (uint16_t)va_arg(args, unsigned int);
            do {
                unsigned char digit;
                if (code == 'x' || code == 'X') {
                    digit = (unsigned char)(magnitude & 15u);
                    magnitude >>= 4;
                } else {
                    digit = (unsigned char)(magnitude % 10u);
                    magnitude /= 10u;
                }
                digits[size++] = digit < 10u ? (char)('0' + digit)
                    : (char)((code == 'x' ? 'a' : 'A') + digit - 10);
            } while (magnitude);
            if (sign && zero) EP_FORMAT_CHAR('-');
            while (width > size + sign) { EP_FORMAT_CHAR(zero ? '0' : ' '); --width; }
            if (sign && !zero) EP_FORMAT_CHAR('-');
            while (size) EP_FORMAT_CHAR(digits[--size]);
        } else {
            while (start != format) EP_FORMAT_CHAR(*start++);
        }
    }

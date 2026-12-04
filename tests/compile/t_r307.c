#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char result;
void main(void) {
    unsigned int id = 0;
    unsigned char b;
    result = fp_init(); fp_cmd[0] = 1; fp_send(1); fp_flush();
    result = fp_read_byte(&b, 2); result = fp_get_reply(3); result = fp_command(1);
    result = fp_verify_password(); result = fp_gen_img(); result = fp_img2tz(1);
    result = fp_reg_model(); result = fp_store(1, id); result = fp_search_lib(1, &id);
    result = fp_identify(&id); result = fp_capture(1); result = fp_wait_remove();
    result = fp_save(id); result = fp_enroll(id); result = fp_delete(id);
    result = fp_delete_all(); result = fp_count(&id);
    result = fp_reply[0] + (unsigned char)fp_score;
}

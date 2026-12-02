#include "servo_voice_command.h"

#include <stdio.h>

int main(void)
{
    static const struct {
        const char *text;
        servo_voice_command_t expected;
    } cases[] = {
        {"打开面罩", SERVO_VOICE_OPEN},
        {"关闭面罩", SERVO_VOICE_CLOSE},
        {"Jarvis，打开面罩！", SERVO_VOICE_OPEN},
        {"Hey Jarvis，把我的面罩打开。", SERVO_VOICE_OPEN},
        {"面罩打开。", SERVO_VOICE_OPEN},
        {"请把这个钢铁侠面罩放下来。", SERVO_VOICE_CLOSE},
        {"可以帮我关上我的面罩吗？", SERVO_VOICE_CLOSE},
        {"頭盔面罩開一下", SERVO_VOICE_OPEN},
        {"關閉這個面罩", SERVO_VOICE_CLOSE},
        {"Open the mask.", SERVO_VOICE_OPEN},
        {"Close the mask.", SERVO_VOICE_CLOSE},
        {"Hey Jarvis, open the visor!", SERVO_VOICE_OPEN},
        {"Close the faceplate.", SERVO_VOICE_CLOSE},
        {"Open Iron Man's face plate.", SERVO_VOICE_OPEN},
        {"Can you close my helmet's face shield?", SERVO_VOICE_CLOSE},
        {"Visor down.", SERVO_VOICE_CLOSE},
        {"不要打开面罩", SERVO_VOICE_NONE},
        {"把面罩不要打开", SERVO_VOICE_NONE},
        {"面罩打开了吗？", SERVO_VOICE_NONE},
        {"面罩打开？", SERVO_VOICE_NONE},
        {"怎么关闭面罩？", SERVO_VOICE_NONE},
        {"我刚才说的是打开面罩", SERVO_VOICE_NONE},
        {"打开面罩然后关闭面罩", SERVO_VOICE_NONE},
        {"打开音量", SERVO_VOICE_NONE},
        {"关闭", SERVO_VOICE_NONE},
        {"Don't close the mask.", SERVO_VOICE_NONE},
        {"Is the visor closed?", SERVO_VOICE_NONE},
        {"Visor down?", SERVO_VOICE_NONE},
        {"Open the mask and close the mask.", SERVO_VOICE_NONE},
        {"Open the server.", SERVO_VOICE_NONE},
        {NULL, SERVO_VOICE_NONE},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        const servo_voice_command_t parsed = servo_voice_command_parse(cases[i].text);
        if (parsed != cases[i].expected) {
            fprintf(stderr, "Case %zu: expected %d, got %d (%s)\n", i + 1, cases[i].expected, parsed,
                    cases[i].text ? cases[i].text : "(null)");
            return 1;
        }
    }
    printf("PASS: %zu English and Chinese command and rejection cases\n", sizeof(cases) / sizeof(*cases));
    return 0;
}

#include "s7.h"
#include <csignal>
#include <format>
#include <iostream>
#include <print>
#include <string>
constexpr const char WALKER_MAIN_SRC[] {
#embed "main.scm" suffix(, )
    0
};

::s7_scheme* scm;
void signal_h(int)
{
    ::s7_free(scm);
    exit(0);
}
constexpr const char BODY[] = R"(
    (let loop ((acc 0))
        (!! "loop" acc)
        (loop (+ acc 1))
        )
    (display "Chuj")
    (newline)
    (display *suspend*)
    (newline)
    (suspend)
    (display *suspend*)
    (newline)
    (display "Chuj 2")
    (newline)
    (suspend)
    (!! "dupsko" 1 2 3 4)
    (display "Did a !! syscall")
    (newline)
    (suspend)
)";

int main(void)
{
    std::signal(SIGINT, signal_h);
    std::string line;
    scm = ::s7_init();
    ::s7_eval_c_string(scm, WALKER_MAIN_SRC);
    ::s7_eval_c_string(scm,
        std::format(R"(
(define body (lambda ()
    (let ((*suspend* #f)
          (*continuation* #f)
          (*syscall* #f))
              {}
      )
))
            )",
            BODY)
            .c_str());
    while (true) {
        std::getline(std::cin, line, '\n');
        ::s7_eval_c_string(scm, line.c_str());
        ::s7_eval_c_string(scm, "(begin (display *syscall*) (newline))");
    }
    ::s7_free(scm);
}

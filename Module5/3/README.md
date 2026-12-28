# Задание 3
Модуль sysfs, управление светодиодами клаиватуры

## Демонстрация работы
Результаты сравнения с выводом `/sys/class/leds/*/brightness`:

![](docs/tests.png)

Доказательство отработки тестов при внесении бага (установка лишь по первым 2 битам маски):

![](docs/tests_fail.png)

## Todo
- [x] secure init & exit
- [x] secure symbols (static)
- [x] autotests
- [ ] use modern handlers instead of ioctl
- [ ] remove limit on 3 leds

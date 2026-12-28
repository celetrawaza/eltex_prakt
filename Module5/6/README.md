# Задание 6
Модуль netfilter

## Демонстрация работы
Запрет одного адреса:

![](docs/manual_1.png)

Запрет нескольких адресов:

![](docs/manual_2.png)

Автотесты:

![](docs/tests.png)

## Todo
- [x] base implementation
  - [x] netfilter
  - [x] sysfs
- [x] secure init & exit
- [x] secure symbols (static)
- [x] modifiable blocklist
- [x] sanitized input
- [x] autotests
  - [ ] use more addresses in tests

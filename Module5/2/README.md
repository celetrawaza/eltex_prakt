# Задание 2
Модуль procfs

## Демонстрация работы
Работа в нормальном режиме:

![](docs/normal.png)

Запись слишком большой строки:

![](docs/overflow.png)

## Todo
- [x] procfs create check
- [x] mem alloc check
- [x] secure write
- [x] secure read
- [x] secure symbols (static)
- [x] autotests
- [ ] prevent potential read past `\0` character

# Задание 4
Модуль chardev

## Демонстрация работы
Ввод текста меньше и больше размера буфера:

![](docs/lifecycle.png)

## Todo
- [x] secure init & exit
- [x] checked write & read
- [x] secure symbols (static)
- [x] atomic access
- [x] autotests
- [ ] prevent potential read past `\0` character

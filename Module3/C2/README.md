# Кросс-задание 2
fork + epoll + timers + IPC

## Использование
Запуск:
```sh
./3_C2_app
```
Операции сервера:
- `create_driver`
- `send_task <pid> <seconds>`
- `get_status <pid>`
- `get_drivers` - статусы всех клиентов
- `delete_driver <pid>`
- `quit`

Сервер завершает работу клиентов путём рассылки им сигналов SIGTERM.

Завершение работы сервера - через `quit` или отправку SIGINT/SIGTERM. 

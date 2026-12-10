#pragma once


/*
    Используется для связи с платой контроллера
*/


#define UART_DEVICE   "/dev/ttyS6"
#define UART_BAUDRATE 921600
#define UART_MODE     "8N1"


namespace UART
{
    bool Init(void (*recv_callback)(uint8 *, int));

    bool IsReady();

    void ReInit();

    void DeInit();

    bool SendByte(uint8);

    // Отправка буфера данных целиком: остаток дописывается после готовности порта
    bool SendBuffer(const void *buffer, int size);

    // \todo Эта функция не должна вызываться напрямую
    void Flush();
}

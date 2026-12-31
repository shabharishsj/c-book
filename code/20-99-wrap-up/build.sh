# bash build.sh NAME.elf [-D...]
set -e
KERNEL=${FREERTOS:-../../../FreeRTOS-LTS/FreeRTOS/FreeRTOS-Kernel}
PORT=$KERNEL/portable/GCC/ARM_CM3
name=$1
shift
arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -nostartfiles --specs=nano.specs --specs=nosys.specs -T chip.ld \
    -I. -isystem "$KERNEL/include" -isystem "$PORT" "$@" \
    main.c startup.c chip.c chip-wires.c i2c.c post-rtos.c control.c guard.c talk.c saver.c \
    heater.c keeper.c crc16.c print.c button.c device.c history.c ring.c \
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$KERNEL/event_groups.c" \
    "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o "$name"

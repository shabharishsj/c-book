# bash board.sh FIRMWARE.elf MEMORY.bin MONITOR.sock
# The device in the emulator. MEMORY.bin is its EEPROM. Over MONITOR.sock, one can
# change the temperature.
if [ ! -f "$2" ]; then
    head -c 512 /dev/zero | tr '\0' '\377' > "$2"
fi
exec qemu-system-arm -M mps2-an385 -display none -serial stdio \
    -monitor "unix:$3,server=on,wait=off" \
    -drive if=none,id=memory,file="$2",format=raw \
    -device tmp105,address=0x48,id=thermometer \
    -device at24c-eeprom,address=0x50,rom-size=512,address-size=1,drive=memory \
    -kernel "$1" 2>/dev/null

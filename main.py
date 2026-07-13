import serial
import time
from supabase import create_client, Client

# --- НАСТРОЙКИ SUPABASE ---
# Возьмите эти данные из настроек вашего проекта Supabase (Project Settings -> API)
SUPABASE_URL = "https://ndxfcpudqgvutbeweubp.supabase.co"
SUPABASE_KEY = "sb_publishable_vTlF12zl4t5sZzW5kGgy4w_O2H7QKpw"

try:
    supabase: Client = create_client(SUPABASE_URL, SUPABASE_KEY)
    print("Соединение с Supabase успешно настроено.")
except Exception as e:
    print(f"Ошибка инициализации Supabase клиента: {e}")
    exit()

# --- НАСТРОЙКИ СЕРИЙНОГО ПОРТА ---
# Замените 'COM3' на порт вашей Arduino (в Linux/Mac это может быть '/dev/ttyUSB0' или '/dev/tty.usbmodem...')
SERIAL_PORT = 'COM3' 
BAUD_RATE = 9600

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    # Ардуино перезагружается при открытии порта, даем ей 2 секунды прийти в себя
    time.sleep(2)  
    print(f"Подключено к порту {SERIAL_PORT}. Ожидание сообщений Морзе (10 сек после ввода)...")
except Exception as e:
    print(f"Не удалось открыть порт {SERIAL_PORT}. Проверьте подключение платы. Ошибка: {e}")
    exit()

# --- ОСНОВНОЙ ЦИКЛ ПЕРЕХВАТА ---
while True:
    try:
        if ser.in_waiting > 0:
            # Читаем строку из порта, декодируем из байт в текст и убираем лишние символы переноса строки
            raw_line = ser.readline()
            line = raw_line.decode('utf-8').strip()
            
            # Пропускаем служебные/приветственные сообщения Ардуино
            if line and not line.startswith("---"):
                print(f"\n[Ввод завершен] Получен текст: '{line}'")
                print("Отправка в Supabase...")
                
                try:
                    # Вставляем запись в таблицу 'morse_messages'. 
                    # Поле 'id' создастся автоматически (если в базе выставлено Identity/Autoincrement)
                    data = supabase.table('morse_messages').insert({"message": line}).execute()
                    print(" Данные успешно сохранены в Supabase!")
                except Exception as db_err:
                    print(f" Ошибка при записи в базу данных: {db_err}")
                    
        time.sleep(0.1) # Легкая пауза, чтобы не нагружать процессор на 100%
        
    except KeyboardInterrupt:
        print("\nСкрипт остановлен пользователем.")
        ser.close()
        break
    except Exception as e:
        print(f"Непредвиденная ошибка в цикле: {e}")
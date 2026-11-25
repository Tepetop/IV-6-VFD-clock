Ten plik opisuje architekturę modułów, budowę sterowników, przekazywanie sprzętu oraz obsługę błędów.
Czytaj go przed zaprojektowaniem nowego modułu, sterownika układu zewnętrznego, maszyny stanów lub protokołu.
Poprawiaj go, gdy wprowadzasz nowy wzorzec projektowy lub zmieniasz sposób komunikacji między warstwami.

# Wzorce architektoniczne i modułowe

## Budowa sterownika i dostęp do sprzętu
- **Pseudoobiektowy uchwyt instancji:** Buduj każdy sterownik wokół struktury uchwytu (`Moduł_Handle_t`) przekazywanej wskaźnikiem jako pierwszy argument każdej funkcji; nigdy nie przechowuj stanu instancji w zmiennych `static` wewnątrz funkcji sterownika.
  ```c
  Display_Status_t Display_SetContrast(Display_Handle_t *disp, uint8_t contrast);
  ```
- **Wstrzykiwanie sprzętu przez `*_Init()`:** Przekazuj wskaźniki na magistrale HAL, porty/piny GPIO oraz callbacki opóźnień jawnie podczas inicjalizacji modułu; nigdy nie deklaruj wewnątrz pliku `.c` dostępu `extern` do globalnych uchwytów peryferiów.
  ```c
  Radio_Status_t Radio_Init(Radio_Handle_t *radio, SPI_HandleTypeDef *hspi,
                            GPIO_TypeDef *cs_port, uint16_t cs_pin,
                            void (*delay_us)(uint32_t us));
  ```
- **Rozdział stanu od konfiguracji uruchomieniowej:** W rozbudowanych modułach aplikacyjnych oddzielaj zmienny stan pracy (`*_Manager_t` / `*_Context_t`) od stałych parametrów i powiązań sprzętowych przekazywanych przez `const *_Config_t *cfg`.
  ```c
  void Link_ProcessTask(Link_Manager_t *ctx, const Link_Config_t *cfg, uint32_t now_tick);
  ```

## Zwracanie wyników i obsługa błędów
- **Dobór typu zwracanego do roli modułu:** W sterownikach sprzętu zwracaj dedykowany enum `Moduł_Status_t` (`0 = MODUŁ_OK`, dodatnie kody dla konkretnych błędów); w czystych modułach logiki/protokołu zwracaj `bool`, a funkcje zapytania nazywaj z członem `Is`/`Can`/`Has` i również zwracaj `bool`.
  ```c
  bool Link_CanEnterSleep(const Link_Manager_t *ctx);
  ```
- **Oddzielenie statusu błędu od odczytanej wartości:** Nigdy nie zwracaj w jednym `uint8_t` wartości rejestru wymieszanej z kodem błędu — zwracaj `Moduł_Status_t`, a odczytane dane zapisuj pod wskaźnik wyjściowy `*out_value`.
  ```c
  Radio_Status_t Radio_ReadStatusReg(Radio_Handle_t *radio, uint8_t *out_status) {
    if ((NULL == radio) || (NULL == out_status)) {
      return RADIO_ERR_PARAM;
    }
    return radio_spi_read(radio, RADIO_REG_STATUS, out_status);
  }
  ```
- **Jawna obsługa każdego kodu błędu:** Sprawdzaj i propaguj wynik każdej wywołanej funkcji mogącej zwrócić błąd; jeśli wynik wywołania best-effort lub formatującego celowo ignorujesz, oznacz to rzutowaniem `(void)`.
  ```c
  Radio_Status_t st = Radio_SetChannel(radio, cfg->channel);
  if (st != RADIO_OK) {
    return st;
  }
  (void)Logger_AppendEvent("RADIO:READY");
  ```
- **Peryferia krytyczne vs best-effort:** Brak krytycznego układu przy starcie kieruj do `Error_Handler()`, natomiast awarię zasobu pomocniczego (np. zapisu na kartę pamięci) obsługuj bez zatrzymywania systemu, oznaczając moduł jako niedostępny i ponawiając inicjalizację po zadanym czasie.
  ```c
  if ((0U == ctx->storage_ready) && ((now_tick - ctx->last_mount_tick) >= RETRY_PERIOD_MS)) {
    ctx->last_mount_tick = now_tick;
    ctx->storage_ready = (STORAGE_OK == Storage_Mount()) ? 1U : 0U;
  }
  ```

## Protokoły, maszyny stanów i konfiguracja kompilacji
- **Czysta warstwa protokołu z autotestem:** Izoluj serializację i walidację ramek binarnych/tekstowych w module niezależnym od nagłówków mikrokontrolera i HAL, dodając funkcję `*_SelfCheck(void)` sprawdzającą pętlę encode/decode.
  ```c
  bool Frame_Encode(const Frame_Payload_t *in, uint8_t *buf, size_t cap, size_t *out_len);
  bool Frame_Decode(const uint8_t *buf, size_t len, Frame_Payload_t *out);
  bool Frame_SelfCheck(void);
  ```
- **Pojedyncze źródło prawdy w maszynach stanów i UI:** Reprezentuj bieżący stan modułu lub aktywny ekran UI za pomocą jednego `enum`, zamiast kilku osobnych flag `in_*_view` wymagających ręcznego zerowania przy przejściach.
  ```c
  typedef enum {
    UI_VIEW_DASHBOARD = 0,
    UI_VIEW_MENU,
    UI_VIEW_SETTINGS,
    UI_VIEW_SCREENSAVER
  } UI_View_t;
  ```
- **Wyłączanie funkcji makrami w pliku nagłówkowym:** Odcinaj opcjonalne podsystemy (np. logi, pamięciożerne bufory historii) flagami `#ifdef` / `#if` wewnątrz nagłówka modułu, zastępując wyłączone funkcje pustymi makrami, aby kod wywołujący pozostał wolny od `#ifdef`.
  ```c
  #if APP_DIAG_LOG_ENABLED
  void Diag_LogValue(const char *tag, int32_t value);
  #else
  #define Diag_LogValue(tag, value) ((void)0)
  #endif
  ```

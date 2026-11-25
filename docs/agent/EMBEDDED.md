Ten plik zawiera reguły programowania niskopoziomowego zegara IV-6: superpętli, przerwań multipleksu i SQW, przycisków, czasu oraz pamięci.
Czytaj go przed pisaniem obsługi przerwań, I2C, timera wyświetlacza lub trybu ustawiania czasu.
Poprawiaj go, gdy zmieniasz architekturę wykonawczą (na przykład przejście na RTOS) albo zasady bezpieczeństwa anod VFD.

Szkic w `main.c` (krok multipleksu co `2 ms` w pętli oraz alarm 2 co minutę) nie jest wzorcem. Obowiązuje architektura z tego pliku.

# Zasady Embedded i czasu rzeczywistego

## Architektura wykonawcza i nieblokowanie CPU
- **Nieblokująca superpętla:** Prowadź program w `while (1)` bez RTOS. Multipleksu nie umieszczaj w tej pętli. Pętla obsługuje flagę 1 Hz, przyciski, tryb `SET` i zapis gotowego bajtu segmentów.
  ```c
  uint32_t now_tick = HAL_GetTick();
  if (clock.sqw_pending != 0U) {
    clock.sqw_pending = 0U;
    if (clock.set_mode == 0U) {
      (void)DS3231_GetDateTime(&clock.rtc, &clock.now);
      App_UpdateDisplayFromTime(&clock.display, &clock.now);
    }
  }
  ButtonTask(&btn_set, now_tick);
  ButtonTask(&btn_plus, now_tick);
  ButtonTask(&btn_minus, now_tick);
  ```
- **Zakaz `HAL_MAX_DELAY` i `HAL_Delay()` w pracy ciągłej:** Do I2C przekazuj `DS3231_I2C_TIMEOUT` (`100 ms`). `HAL_Delay()` dopuszczaj tylko na czas inicjalizacji, zanim wystartuje timer multipleksu. W pętli odmierzaj czas odejmowaniem `(now_tick - start_tick) >= period_ms`.
  ```c
  if (HAL_I2C_Master_Transmit(hrtc->hi2c, hrtc->i2c_addr, buf, len,
                              DS3231_I2C_TIMEOUT) != HAL_OK) {
    return DS3231_ERR_I2C;
  }
  ```
- **Krótki krok multipleksu:** `IV6_RefreshStep()` wolno wołać wyłącznie z przerwania timera około `1 kHz`. Funkcja tylko bit-banguje GPIO `74HC595` (cztery `__NOP()` między zboczami). Nie dodawaj w niej `HAL_Delay()`, pętli `DWT` ani transmisji I2C.

## Przerwania (ISR), `volatile` i komunikacja z pętlą główną
- **Timer multipleksu jest najwyższym przerwaniem aplikacyjnym:** W ISR timera wywołaj tylko `IV6_RefreshStep()`. Nie czytaj DS3231, nie obsługuj przycisków i nie parsuj trybu `SET`.
  ```c
  void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
  {
    if (htim == mux_tim) {
      IV6_RefreshStep(mux_display);
    }
  }
  ```
- **SQW 1 Hz tylko stawia flagę:** W `EXTI` zapisz `volatile` flagę i wyjdź. Kasuj ją w pętli **przed** odczytem I2C, żeby zbocze, które przyjdzie w trakcie transakcji, nie zniknęło. Czas na wyświetlacz bierz z `DS3231_GetDateTime()`, nie z licznika programowego.
  ```c
  void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
  {
    if (gpio_pin == clock.sqw_pin) {
      clock.sqw_pending = 1U;
    } else {
      ButtonIRQHandler(&btn_set, gpio_pin);
    }
  }
  ```
- **Jeden pisarz bufora lamp:** `DigitSegments[]` zapisuje wyłącznie pętla główna, a przerwanie timera tylko je czyta. Nowy wygląd cyfry policz w zmiennej lokalnej i zapisz jednym bajtem. `IV6_Blank()` oraz każda zmiana `ScanIndex` z pętli wymaga chwilowego wyłączenia przerwania multipleksu. Nie wołaj `IV6_RefreshStep()` z pętli, gdy timer już działa.
- **Przyciski maszyną stanu, nie kolejką bajtów:** `SET`, `+` i `–` obsługuj w pętli przez `ButtonTask()` (drgania, długie wciśnięcie, repetycja). Z `EXTI` wolno tylko ustawić flagę przycisku. Bufor kołowy dodawaj dopiero wtedy, gdy jedno przerwanie może zostawić kilka różnych zdarzeń, zanim pętla je zbierze. Flaga 1 Hz takim buforem nie jest.
- **Tryb ustawiania nie tyka biegnącego czasu:** Wejście i wyjście robi `SET`. Krótki `SET` przełącza edycję godzin → minut. `+` i `–` zmieniają wybraną wartość w kopii czasu trzymanej w RAM. Dopóki tryb trwa, pętla ignoruje flagę SQW przy aktualizacji wyświetlacza i nie inkrementuje czasu. Wyjście z trybu wykonuje jeden `DS3231_SetDateTime()` z pętli, potem wraca do odczytu z SQW.

## Magistrale, NVIC i anody
- **I2C tylko z kontekstu pętli:** DS3231 jest jedynym układem na I2C w V1. Nie wołaj HAL I2C z ISR timera ani z `EXTI`. Adres 7-bit to `0x68`.
- **Hierarchia NVIC (grupa `NVIC_PRIORITYGROUP_4`):** Po dodaniu timera i SQW ustaw priorytety tak, aby multipleks był ważniejszy od SQW, a SQW ważniejszy od przycisków. `SysTick` zostaje najniżej i nie jest wyłączany. Dzisiejszy `EXTI15_10` ma priorytet `0`, bo w `.ioc` nie ma jeszcze timera — nie zostawiaj przycisku ponad multipleksem.
  ```c
  HAL_NVIC_SetPriority(TIMx_IRQn, 1U, 0U);
  HAL_NVIC_SetPriority(EXTIx_SQW_IRQn, 2U, 0U);
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 4U, 0U);
  ```
- **Brak DMA, UART, SPI i współdzielonej magistrali:** Segmenty i siatki idą przez GPIO `74HC595`, nie przez SPI. Nie włączaj przerwań DMA „na zapas” i nie przenoś reguł współdzielenia `CS` z innych projektów.
- **Bez watchdoga i bez uśpienia:** W V1 nie uruchamiaj `IWDG`, `WWDG` ani `HAL_PWR_EnterSTOPMode()`. Nie wołaj `HAL_SuspendTick()` — pętla i przyciski stoją na `HAL_GetTick()`.
- **Martwa pętla błędu gasi anody:** Zanim `Error_Handler()` wyłączy przerwania i zostanie w `while (1)`, wyłącz wyjścia `74HC595` (`OE` aktywne niskie, więc stan wysoki). Inaczej ostatnia siatka zostaje pod około `30 V`.
  ```c
  void Error_Handler(void)
  {
    HC595_SetOutputEnable(&shift_reg, false);
    __disable_irq();
    while (1) {
    }
  }
  ```

## Pamięć
- **Brak sterty:** Nie używaj `malloc` ani `free`. Bufory czasu, przycisków i ramek wyświetlacza trzymaj statycznie. `nano.specs` jest linkowane bez `_printf_float`; tekst formatuj przez `snprintf()` tylko gdy naprawdę jest potrzebny, bez konwersji `float`.

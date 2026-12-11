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
  ButtonTask(&btn_set);
  ButtonTask(&btn_dec);
  ButtonTask(&btn_inc);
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
    if (htim == &htim2) {
      IV6_RefreshStep(mux_display);
    }
  }
  ```
- **SQW 1 Hz tylko stawia flagę:** `PA2` (`SQW_IN`) jest zboczem narastającym. W `EXTI` zapisz `volatile` flagę i wyjdź. Kasuj ją w pętli **przed** odczytem I2C, żeby kolejne zbocze nie zniknęło w trakcie transakcji. Czas na wyświetlacz bierz z `DS3231_GetDateTime()`, nie z licznika programowego. Przyciski `PA10`/`PA11`/`PA12` nie wchodzą do tego callbacku.
  ```c
  void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
  {
    if (gpio_pin == SQW_IN_Pin) {
      clock.sqw_pending = 1U;
    }
  }
  ```
- **Jeden pisarz bufora lamp:** `DigitSegments[]` zapisuje wyłącznie pętla główna, a przerwanie timera tylko je czyta. Nowy wygląd cyfry policz w zmiennej lokalnej i zapisz jednym bajtem. `IV6_Blank()` oraz każda zmiana `ScanIndex` z pętli wymaga chwilowego wyłączenia przerwania multipleksu. Nie wołaj `IV6_RefreshStep()` z pętli, gdy timer już działa.
- **Przyciski maszyną stanu w pętli:** `SET` (`PA10`), `–` (`PA11`) i `+` (`PA12`) inicjalizuj jako `BUTTON_MODE_POLLING` i obsługuj przez `ButtonTask()` (drgania, długie wciśnięcie, repetycja). Nie ustawiaj ich jako EXTI. Wciśnięcie to stan niski. Bufor kołowy dodawaj dopiero wtedy, gdy jedno przerwanie może zostawić kilka różnych zdarzeń, zanim pętla je zbierze. Flaga 1 Hz takim buforem nie jest.
- **Tryb ustawiania nie tyka biegnącego czasu:** Wejście i wyjście robi `SET`. Krótki `SET` przełącza edycję godzin → minut. `+` i `–` zmieniają wybraną wartość w kopii czasu trzymanej w RAM. Dopóki tryb trwa, pętla ignoruje flagę SQW przy aktualizacji wyświetlacza i nie inkrementuje czasu. Wyjście z trybu wykonuje jeden `DS3231_SetDateTime()` z pętli, potem wraca do odczytu z SQW.

## Magistrale, NVIC i anody
- **I2C tylko z kontekstu pętli:** DS3231 wisi na `I2C1` (`PB6`/`PB7`, `100 kHz`) i jest jedynym układem na tej magistrali. Wołaj blokujące `HAL_I2C_Master_Transmit` / `Receive` z pętli, z timeoutem `DS3231_I2C_TIMEOUT`. Nie wołaj ich z ISR `TIM2` ani z `EXTI`. Adres 7-bit to `0x68`. Przerwania `I2C1_EV` i `I2C1_ER` są włączone w CubeMX, ale nie przerzucaj sterownika na wariant `*_IT`.
- **Hierarchia NVIC (grupa `NVIC_PRIORITYGROUP_4`):** Niższa liczba oznacza pilniejsze przerwanie. `TIM2` (multipleks) jest najpilniejszy, potem `EXTI2` (SQW na `PA2`), potem `I2C1_EV` i `I2C1_ER` (ten sam poziom, żeby nie zagnieżdżały się nawzajem), na końcu `EXTI15_10` (`PC13`). `SysTick` ma priorytet `15` (`TICK_INT_PRIORITY`) i nie jest wyłączany. Wartości siedzą w `IV6_Clock.ioc` oraz w `HAL_NVIC_SetPriority()` generowanym przez CubeMX.
  ```c
  HAL_NVIC_SetPriority(TIM2_IRQn, 1U, 0U);
  HAL_NVIC_SetPriority(EXTI2_IRQn, 2U, 0U);
  HAL_NVIC_SetPriority(I2C1_EV_IRQn, 3U, 0U);
  HAL_NVIC_SetPriority(I2C1_ER_IRQn, 3U, 0U);
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 4U, 0U);
  ```
- **Brak DMA, UART, SPI i współdzielonej magistrali:** Segmenty i siatki idą przez GPIO `74HC595`, nie przez SPI. Nie włączaj przerwań DMA „na zapas” i nie przenoś reguł współdzielenia `CS` z innych projektów.
- **Bez watchdoga i bez uśpienia:** W V1 nie uruchamiaj `IWDG`, `WWDG` ani `HAL_PWR_EnterSTOPMode()`. Nie wołaj `HAL_SuspendTick()` — pętla i przyciski stoją na `HAL_GetTick()`.
- **Martwa pętla błędu gasi anody:** Zanim `Error_Handler()` wyłączy przerwania i zostanie w `while (1)`, wyłącz wyjścia `74HC595` (`OE` aktywne niskie, więc stan wysoki). Inaczej ostatnia lampa zostaje wysterowana przez ULN2803A pod około `30 V`.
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

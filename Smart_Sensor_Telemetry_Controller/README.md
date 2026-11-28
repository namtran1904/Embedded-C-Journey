# 🛸 Smart Sensor Telemetry Controller

> **A step-by-step learning log of building a hardware-agnostic, bare-metal C telemetry pipeline under guided mentorship.**

This project marks my transition from solving isolated C exercises (following the K&R C book) to building a complete **multi-file embedded firmware architecture**. I did not design this architecture from scratch on my own—instead, I built it step by step under guided mentorship. At each stage, I received architectural hints and code reviews, wrote all the code myself, fixed real bugs, and connected the modules together.

The entire project is written to be hardware-agnostic so it can be compiled and tested 100% on a PC (GCC) before porting to an **STM32L031K6 Nucleo** microcontroller.

---

## 🎯 Goals & Architecture

Instead of putting everything into a single `main.c` file or doing heavy math inside an interrupt handler, this project follows a classic **Producer – Consumer** firmware pattern:

1. **Producer (Interrupt Context - ISR):** Fast and safe. An incoming byte hits the simulated UART register $\rightarrow$ triggers an interrupt $\rightarrow$ pushes the byte into a Ring Buffer and exits immediately.
2. **Consumer (Main Loop Context):** Reads bytes safely inside a Critical Section $\rightarrow$ passes each byte through a Finite State Machine (FSM) to filter noise $\rightarrow$ verifies Checksum and unpacks the binary frame $\rightarrow$ runs Q15 fixed-point math (without an FPU) $\rightarrow$ triggers an event Callback.

```text
[ Incoming Sensor / Noise Bytes ]
             │
             ▼
1. Mock UART (ISR / RDR)         ──► Simulates STM32L031 registers (bit 5 RXNE)
             │
             ▼
2. Critical Section              ──► Interrupt lock/unlock with nesting count
             │
             ▼
3. Ring Buffer (FIFO)            ──► Raw byte queue to prevent RAM overflow
             │
             ▼
4. FSM Protocol Parser           ──► 3-state machine filtering noise [0xAA ... 0x55]
             │
             ▼
5. Packed Struct + XOR + Swap    ──► Checksum check, 7-byte mapping & endianness swap
             │
             ▼
6. Fixed-Point Math (Q15)        ──► Integer scaling with saturation protection
             │
             ▼
7. Event Callback                ──► Calls back into the application event handler
```

---

## 📁 Project Structure

Following proper C modularity, I separated **interfaces (`.h`)** from **implementations (`.c`)**, and hid internal helper functions and variables using the `static` keyword:

```text
Smart_Sensor_Telemetry_Controller/
├── header/
│   ├── critical_section.h    # Interrupt lock/unlock & interrupt state query
│   ├── mock_uart.h           # Virtual USART2 registers (ISR, RDR) & RXNE bitmask
│   ├── ring_buffer.h         # FIFO Ring Buffer
│   ├── protocol_parser.h     # FSM states, packed packet struct & Callback setup
│   └── q15_math.h            # Q15 fixed-point arithmetic & saturation limits
├── source/
│   ├── critical_section.c
│   ├── mock_uart.c
│   ├── ring_buffer.c
│   ├── protocol_parser.c
│   ├── q15_math.c
│   └── main.c                # Integration tests across all 3 stages
└── README.md
```

---

## 📡 Binary Packet Format (7 Bytes)

Each valid packet has a fixed length of **7 bytes**, with the 16-bit sensor value transmitted in Big-Endian order:

```text
[ START ] [ CMD_ID ] [ VAL_HIGH ] [ VAL_LOW ] [ STATUS ] [ CHECKSUM ] [ STOP ]
  0xAA       0x01       (16-bit Q15 Value)       0/1      XOR(1..4)     0x55
```

* **`START` / `STOP`:** `0xAA` and `0x55` are used to synchronize frames amidst random line noise.
* **`VAL_HIGH` / `VAL_LOW`:** 16-bit sensor measurement in Q15 format.
* **`STATUS`:** `0` = Safe/Normal, non-zero = Warning/Alert.
* **`CHECKSUM`:** `XOR` of the 4 middle payload bytes (`CMD_ID ^ VAL_HIGH ^ VAL_LOW ^ STATUS`) to detect corrupted bits on the wire.

---

## 🪜 Step-by-Step Guided Journey

### 🔹 Stage 1: Multi-file Setup & Data Pipeline
* **What I built (guided):** Combined 3 earlier standalone exercises (`Critical Section`, `Mock Register`, `Ring Buffer`) into separate `.h` and `.c` files. Adapted the mock registers from GPIO to **STM32L031K6 `USART_ISR` / `USART_RDR`** (with `RXNE` at bit 5), and added a getter function so `mock_uart` can check whether interrupts are currently enabled.
* **Tests passed (Stage 1):**
  * *Test 1.1:* Sent 10 bytes through Mock UART $\rightarrow$ popped all 10 bytes in exact order.
  * *Test 1.2:* Limited Ring Buffer capacity to 5 bytes and pushed 10 bytes $\rightarrow$ safely blocked overflow after 5 bytes.
  * *Test 1.3:* Locked interrupts with `Enter_Critical()` and injected `0x77` $\rightarrow$ proved the ISR was blocked and 0 bytes entered the Ring Buffer.

### 🔹 Stage 2: Protocol Decoder (`protocol_parser`)
* **What I built (guided):**
  * Implemented a **3-state FSM** (`WAIT_FOR_START` $\rightarrow$ `WAIT_FOR_TRANSFER` $\rightarrow$ `WAIT_FOR_END`) to skip garbage bytes and recover cleanly from framing errors.
  * Applied `__attribute__((packed))` on `Sensor_Packet_t` (7 bytes) and wrote a 16-bit byte swapper (`Combine_Byte`) to convert Big-Endian wire data to Little-Endian.
  * Added XOR Checksum verification across the 4 payload bytes.
* **Tests passed (Stage 2):** Used a **pointer array + length array** to feed 4 test cases (valid packet with noise $\rightarrow$ bad checksum $\rightarrow$ bad stop byte $\rightarrow$ valid recovery packet with `status = 1`). Noise and corrupted packets were dropped, and only the 2 valid packets (`0x4000` and `0x2000`) were decoded.

### 🔹 Stage 3: Q15 Math & Event Callback (End-to-End)
* **What I built (guided):**
  * Packaged `q15_math` and upgraded `Q15_Mult` and `Float_to_Q15` with **saturation clamping** to prevent integer overflow on extreme values (`-1.0 * -1.0`).
  * Added a function-pointer **Callback** (`PacketCallBack_t`) to `Parser_t`, keeping `Packet_Update` private (`static`) inside `protocol_parser.c`.
* **Tests passed (Stage 3):** Registered `Data_Process` as the callback handler. When feeding bytes into `Parser_Process_Byte`, valid packets automatically trigger Q15 scaling (multiplying by `0.5`) and print system alerts:
  * Packet `0x4000` (`0.5`) $\rightarrow$ `0.250000` (`Safe`)
  * Packet `0x2000` (`0.25`) $\rightarrow$ `0.125000` (`Warning Alert`)

---

## ⚙️ Build & Run

Run the following command from the root directory `Smart_Sensor_Telemetry_Controller` with strict compiler warnings enabled:

```bash
gcc -Wall -Wextra -Iheader source/*.c -o test && ./test
```

### Expected Output Summary

```text
Test so 1!
Test 1.1! -> Popped all 10 bytes (0x12 ... 0x34)
Test 1.2! -> Popped 5 bytes safely (overflow blocked)
Test 1.3! -> Interrupt status: 0, bytes popped: 0

Test so 2!
Total packet size: 7
cmd_id_byte:0x01, value_byte:0x4000, value_byte:16384, status_byte: 0
cmd_id_byte:0x01, value_byte:0x2000, value_byte:8192, status_byte: 1

Test so 3!
Total packet size: 7
[SYSTEM EVENT]: Valid packet received!
CMD = 0x01
Processed Value = 0.250000 -> Status: Safe
[SYSTEM EVENT]: Warning Alert!
CMD = 0x01
Processed Value = 0.125000 -> Status: Unsafe
```

---

## 💡 Key Lessons Learned Through Code Reviews

Building this under mentorship helped me catch and fix several classic C bugs that I would have missed on my own:

1. **Pointer Assignment (`p1 = p2`) vs. Value Copy (`*p1 = *p2`):** Assigning a pointer parameter inside a function only redirects the local copy and gets lost when the function returns. To copy decoded packet data back to `main()`, dereferencing both sides (`*p1 = *p2`) is required.
2. **The `sizeof` Trap on Pointers:** Calling `sizeof(&var)` or `sizeof(Packet_List[i])` returns the size of a **pointer** (`8` bytes on a 64-bit PC), not the size of the original struct or array.
3. **`__attribute__((packed))` & Cortex-M0+ Alignment:** On ARM Cortex-M0+ (STM32L031), unaligned memory access causes a **HardFault**. Only raw wire-protocol structs (`Sensor_Packet_t`) should be `packed`; internal state structs (`Parser_t`, `Ring_Buffer_t`) must stay naturally aligned.
4. **Why Diverse Test Cases Matter:** An off-by-one bug in my `Check_Sum` loop accidentally passed Packet 1 (because its `status` byte was `0`), and was only exposed by Packet 4 (whose `status` byte was `1`).
5. **Always Compile with `-Wall -Wextra`:** Compiler warnings immediately caught subtle mistakes such as writing `=` instead of `!=` in an `if` condition, or forgetting a `return` statement after a `switch-case`.

---

## 🔜 Next Steps

* **v1.1 Improvements:** Upgrade XOR Checksum to **CRC-16** and add a **Q15 EMA low-pass filter** to smooth noisy sensor signals.
* **Hardware Porting (STM32L031K6):** Configure `USART2` using STM32CubeMX (`.ioc`), replace `mock_uart.c` with real UART interrupts/DMA, and replace the mock flag in `critical_section.c` with `__disable_irq()` / `__enable_irq()`, while keeping `ring_buffer`, `protocol_parser`, `q15_math`, and the `Callback` layer 100% unchanged.

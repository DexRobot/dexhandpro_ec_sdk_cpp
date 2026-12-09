# DexHand021Pro EtherCAT SDK — Interface Reference

Version 1.0.4 — 2026-12-08

| **Item**             | **Value**                                      |
| -------------------- | ---------------------------------------------- |
| Document version     | 1.0.4                                          |
| Matching SDK         | `sdkVersion() == "1.0.4"`                      |
| Supported product    | DexHand021Pro                                  |
| Fieldbus             | EtherCAT (SOEM)                                |
| Supported firmware   | EC application ≥ V1.1, CTRL application ≥ V1.2.0 |
| Last updated         | 2026-12-07                                     |

> Chinese version: [README.md](README.md)

## 1. About This Document

This document describes the public interfaces of the DexHand021Pro SDK for C++
developers: the `DexHand` and `DexHand_Pro` classes, their parameters, return
values and usage constraints.

All interfaces live in:

```cpp
namespace DexRobot::Dex021;
```

The public header is:

```cpp
#include "DexHand.h"
```

The SDK version is available at runtime:

```cpp
const char* sdkVersion();
```

Interface names, type names and enumerator values in this document match the
header files.

## 2. Product and Bus Topology

One DexHand021Pro is connected to the host through a single EtherCAT bus. The
hand exclusively owns the bus: one SDK instance corresponds to one network
interface and one hand.

A hand consists of the following slaves:

| **Slave** | **Role**              |
| --------- | --------------------- |
| Pusher 0  | SEENPIN pusher        |
| Pusher 1  | SEENPIN pusher        |
| Hand board 0 | Thumb board        |
| Hand board 1 | Four-finger board  |

The SDK exposes 16 semantic joints:

- 4 thumb joints;
- 3 joints each for the index, middle, ring and little fingers.

## 3. Environment and Integration

### 3.1 Requirements

| **Item**        | **Requirement**                                                                 |
| --------------- | -------------------------------------------------------------------------------- |
| Operating system | Windows 10/11 x64; Ubuntu 22.04 / 24.04 x86_64                                  |
| Compiler        | Windows: MSVC v143; Linux: GCC 11+ (or Clang with a compatible libstdc++)        |
| C++ standard    | C++20                                                                           |
| Network runtime | Windows: Npcap (installed separately); Linux: none (raw sockets)                 |
| Runtime library | Windows: Microsoft Visual C++ 2015–2022 x64 Redistributable; Linux: libstdc++    |

**Before running on Windows:**

- Install Npcap from the official channel and enable **WinPcap API-compatible
  mode**. Npcap is not bundled with this SDK.
- `wpcap.dll` is delay-loaded: without Npcap, `dexhandpro.dll` still loads, but
  adapter scanning returns an empty list and connect() fails with
  `DEPENDENCY_MISSING`. Install Npcap before use.
- Install the **Microsoft Visual C++ 2015–2022 x64 Redistributable**.
- Npcap grants adapter access to administrators only by default, so programs
  using this SDK usually need to run with administrator privileges.
- **A system update can corrupt the Npcap installation**: if scanning/connecting
  becomes intermittent after a Windows feature or vendor driver update
  (`STATE_TRANSITION_FAILED`, pusher `AL=0x001E`, `[pusher] ... TxPDO map
  rollback failed`) while the same device works on Linux, the pcap transport is
  the likely culprit rather than device firmware or SDK logic. Reinstall Npcap
  (WinPcap API-compatible mode) and retry.

**Before running on Ubuntu:**

- The process needs **root** or `CAP_NET_RAW` to open the EtherCAT interface.
- The EtherCAT interface must be dedicated: do not assign an IP address and do
  not let NetworkManager manage it.

- `setcap` can grant the capability to a single program, avoiding `sudo`:

```bash
sudo setcap cap_net_raw,cap_sys_nice+ep ./build/bin/Release/hand_status_demo
```

- Without root or the capability, `scanDexInterfaces()` / `scan_dex_interfaces()`
  return an empty list instead of raising an exception.

### 3.2 Release-Only Distribution

Only Release binaries are shipped:

- Windows: `dexhandpro.dll` / `dexhandpro.lib`, no PDB;
- Linux: `libdexhandpro.so`.

**Windows / MSVC:**

The public interfaces use C++ standard-library types. MSVC Debug builds use the
debug CRT and STL (`/MDd`, `_ITERATOR_DEBUG_LEVEL=2`), which is ABI-incompatible
with the Release DLL. Therefore:

- Consumer projects must build with **Release** or **RelWithDebInfo**; both use
  the release CRT (`/MD`);
- When integrating through the bundled CMake package, building with **Debug**
  reports a compile-time error in `DexHand.h` instructing you to switch to
  Release/RelWithDebInfo. Projects that configure include/lib paths manually
  must ensure `/MD` themselves;
- The C++ interface is delivered as headers: compile against the `include/` and
  `libs/` shipped in this package. Do not mix headers or libraries from other
  sources or other SDK versions.

**Linux / GCC:**

- Release or RelWithDebInfo is recommended for consumer projects;
- The SDK is built with GCC 11.4 / libstdc++ (`GLIBCXX_3.4.29`); do not use a
  compiler older than GCC 11;
- Do not define `_GLIBCXX_DEBUG` in consumer projects: libstdc++ debug mode
  changes the STL layout and is incompatible with the SDK.

### 3.3 Initialization Sequence

Typical call sequence:

```cpp
scanInterfaces / scanDexInterfaces
  → createInstance or construct DexHand_Pro
  → connect
  → setControlMode
  → setHandCommand / moveJoint (hand), setPusherCommand / movePusher (pushers)
  → getHandStatus / setStatusRxCallback (hand state), getPusherStatus (pusher state)
  → emergencyStop (while moving)
  → disconnect
```

### 3.4 Package Layout and CMake Integration

SDK root layout:

```text
dexhandpro_ec_sdk_cpp/
├── CMakeLists.txt
├── include/
│   ├── DexHand.h
│   ├── commondef.h
│   └── DateTimeUtils.h
├── libs/
│   ├── windows/
│   │   ├── dexhandpro.dll
│   │   └── dexhandpro.lib
│   ├── linux/
│   │   └── libdexhandpro.so
│   └── cmake/
│       └── DexHandPro/
│           └── DexHandProConfig.cmake
└── examples/
    ├── CMakeLists.txt
    ├── hand_status_demo.cpp
    ├── hand_move_demo.cpp
    └── hand_sdo_demo.cpp
```

Responsibilities of the CMake files:

| **File**                                       | **Purpose**                                                                                                                                       |
| ---------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| `CMakeLists.txt`                               | SDK package entry point: validates the toolchain (MSVC v143 on Windows), creates the `DexHandPro::dexhandpro` imported target per platform, adds examples and provides `dexhandpro_deploy()`; it does not build the SDK itself |
| `examples/CMakeLists.txt`                      | Builds and links the example programs. Reuses the imported target when configured from the SDK root; when configured standalone it loads the SDK via `find_package` and copies the platform Release runtime after the build |
| `libs/cmake/DexHandPro/DexHandProConfig.cmake` | Entry point for `find_package(DexHandPro CONFIG REQUIRED)` in customer projects: locates headers and the platform Release binaries, defines the imported target and `dexhandpro_deploy()` |

Building the bundled examples:

```bash
# Linux
cmake -S . -B build -G Ninja
cmake --build build -j
sudo ./build/bin/Release/hand_status_demo
```

```powershell
# Windows
cmake -S . -B build
cmake --build build --config Release
.\build\bin\Release\hand_status_demo.exe
```

Integrating the SDK into a customer project:

```cmake
find_package(DexHandPro CONFIG REQUIRED)
target_link_libraries(app PRIVATE DexHandPro::dexhandpro)
dexhandpro_deploy(app)
```

### 3.5 Threading and Concurrency Model

- **Command interfaces** (`connect` / `disconnect` / `setControlMode` /
  `setHandCommand` / `moveJoint` / `resetJoints` / `emergencyStop`, device
  reads/writes other than `getHandStatus`, maintenance and upgrade operations)
  must be called **serially by the caller**: one command thread per instance at
  any point in time.
- **Query interfaces** (`getHandStatus`, `getHandInfo`, `getDiagnostics`,
  `getHandCommand`, `getPusherStatus`, `getTactile`, `isConnected`,
  `isPdoHealthy`) may be called concurrently with commands; the SDK synchronizes
  them internally.
- **Status callbacks** run on the PDO real-time thread (up to 1 kHz, bounded by
  `setRealtimeResponse`). Callbacks must be short and non-blocking. Do not call
  SDO, maintenance or connection APIs from a callback. Exceptions thrown by the
  callback are caught and ignored by the SDK; they do not terminate the PDO
  thread.
- **Error callbacks** run synchronously on the calling thread that triggered
  the error, not on the PDO thread. `errorCode()` / `errorMessage()` describe
  the most recent failure and may be overwritten by later calls; read them
  immediately after a failed call.
- Do not re-enter command interfaces of the same instance from either callback.

## 4. Instance Creation and Connection

### 4.1 DexHand::scanInterfaces

```cpp
static std::vector<InterfaceInfo> scanInterfaces(
    AdapterType adapterType = AdapterType::EC_SOEM);
```

Lists the network interfaces available for EtherCAT on the system.

Parameters:

| **Parameter** | **Type**      | **Description**                             |
| ------------- | ------------- | ------------------------------------------- |
| `adapterType` | `AdapterType` | Adapter type; currently `AdapterType::EC_SOEM` |

Returns: a list of `InterfaceInfo`.

`InterfaceInfo` fields:

| **Field**     | **Type**      | **Description**                 |
| ------------- | ------------- | ------------------------------- |
| `name`        | `std::string` | Interface name used to create an instance |
| `description` | `std::string` | Physical adapter description    |

### 4.2 DexHand::scanDexInterfaces

```cpp
static std::vector<InterfaceInfo> scanDexInterfaces(
    AdapterType adapterType = AdapterType::EC_SOEM);
```

Returns only the network interfaces on which DexHand021Pro slaves are currently
detected.

The return value is identical to `scanInterfaces`. Prefer this function when
selecting an adapter.

### 4.3 DexHand::createInstance

```cpp
static PTR createInstance(ProductType productType,
    AdapterType adapterType, const std::string ifName);
```

Creates an instance for one hand.

Parameters:

| **Parameter** | **Type**            | **Description**                                     |
| ------------- | ------------------- | --------------------------------------------------- |
| `productType` | `ProductType`       | Product type; use `ProductType::DX021_PRO` for 021Pro |
| `adapterType` | `AdapterType`       | Adapter type; currently `AdapterType::EC_SOEM`      |
| `ifName`      | `const std::string` | Interface name taken from the scan result           |

Returns: `DexHand::PTR`. Returns a null pointer for unsupported product types.

The instance is not connected yet; call `connect()` afterwards.

### 4.4 Constructing DexHand_Pro Directly

```cpp
DexHand_Pro(AdapterType adapterType, const std::string ifName);
```

Constructs a 021Pro instance directly.

The `adapterType` and `ifName` parameters are the same as in `createInstance`.

The resulting `DexHand_Pro` instance still requires `connect()`.

### 4.5 DexHand_Pro Destructor

```cpp
~DexHand_Pro() override;
```

Destroys the instance and releases the native resources; an active connection is
closed first.

### 4.6 connect

```cpp
virtual bool connect(bool listen) = 0;
bool connect(bool listen, uint32_t timeoutMs);   // DexHand_Pro overload
```

Establishes the full control connection.

The internal sequence is:

- Open the EtherCAT interface and verify that the slave count is stable;
- Scan and configure the slaves;
- Perform SDO identification in SAFE_OP;
- Map the PDOs and enable DC;
- Enter OP. The PDO thread starts when OP is requested and sends process data
  continuously at the configured cycle;
- After OP is reached, SDO transfers run through the cyclic mailbox and no
  longer block the PDO frames.

Parameters:

| **Parameter** | **Type** | **Description**                                                                 |
| ------------- | -------- | ------------------------------------------------------------------------------- |
| `listen`      | `bool`   | true allows status callbacks; false suppresses them. PDO, DC and the status snapshot run either way |

Returns: true on success, false on failure.

On failure, read `errorCode()` and `errorMessage()`.

Notes:

- `connect()` blocks and can take several seconds while the bus is configured.
- `connect(listen, timeoutMs)` applies an overall timeout to the whole
  connection procedure (default 10 s). On timeout it returns `CONN_TIMEOUT`;
  the adapter has already been cleaned up and the call can be retried
  immediately.
- Connecting while the hand is still powering up (indicator flashing) fails
  **quickly** because the slave count is unstable, instead of hanging. Wait
  until the indicator stops flashing, refresh the adapter list and connect
  again.
- `listen` only controls user status callbacks; the PDO thread and the
  `getHandStatus()` snapshot are unaffected.
- Callbacks are also gated by the `enable` flag of
  `setRealtimeResponse(rate, enable)` (enabled by default).
- Do not call `connect()` from a status or error callback.
- The control connection only accepts the V1.1 hand-board PDO layout.

### 4.7 disconnect

```cpp
virtual bool disconnect() = 0;
```

Closes the current connection.

Behavior:

- Clears the command slot;
- Stops the PDO thread;
- Restores the outputs to a safe state;
- Returns the bus to INIT;
- Closes the interface.

Returns: true on success.

### 4.8 isConnected

```cpp
virtual bool isConnected() const = 0;
```

Returns: true when a control connection is active.

### 4.9 isAvailable

```cpp
bool isAvailable() const;
```

Returns: true when the adapter is open.

### 4.10 productType

```cpp
virtual ProductType productType() const = 0;
```

Returns the product type of the instance. 021Pro returns
`ProductType::DX021_PRO`.

### 4.11 sdkVersion

```cpp
const char* sdkVersion();
```

Returns the SDK version string, for example `"1.0.4"`.

### 4.12 getHandInfo

```cpp
virtual bool getHandInfo(HandInfo& out) const = 0;
```

Reads the topology information of the connected hand.

Parameters:

| **Parameter** | **Type**    | **Description**    |
| ------------- | ----------- | ------------------ |
| `out`         | `HandInfo&` | Output hand topology |

Returns: true on success.

`HandInfo` fields:

| **Field**     | **Type**        | **Description**                          |
| ------------- | --------------- | ---------------------------------------- |
| `side`        | `HandSide`      | Left / right / unknown                   |
| `moduleCount` | `uint8_t`       | Number of detected hand boards           |
| `pusherCount` | `uint8_t`       | Number of detected pushers               |
| `modules`     | `ModuleInfo[2]` | Board information; valid range `[0, moduleCount)` |
| `pushers`     | `PusherInfo[2]` | Pusher information; valid range `[0, pusherCount)` |

`ModuleInfo` fields:

| **Field** | **Type**     | **Description**                  |
| --------- | ------------ | -------------------------------- |
| `module`  | `HandModule` | Hand-board role                  |
| `version` | `PdoVersion` | PDO version                      |
| `op`      | `bool`       | Whether the slave is in OP       |

`PusherInfo` fields:

| **Field**        | **Type**   | **Description**                    |
| ---------------- | ---------- | ---------------------------------- |
| `id`             | `PusherId` | Pusher index                       |
| `op`             | `bool`     | Whether the slave is in OP         |
| `hasForceSensor` | `bool`     | Whether a force sensor is mapped   |

## 5. Status Callbacks and Snapshots

### 5.1 Status Callback Type

```cpp
using StatusRxDataCallBack =
    std::function<void(const char* ifName, const DX21StatusRxData* status)>;
```

Parameters:

| **Parameter** | **Description**                                         |
| ------------- | ------------------------------------------------------- |
| `ifName`      | Interface name; valid for the lifetime of the hand      |
| `status`      | Snapshot pointer; valid only during the callback        |

### 5.2 setStatusRxCallback

```cpp
virtual void setStatusRxCallback(
    const StatusRxDataCallBack& cb) const = 0;
```

Registers or clears the status callback.

Parameters:

| **Parameter** | **Type**               | **Description**                              |
| ------------- | ---------------------- | -------------------------------------------- |
| `cb`          | `StatusRxDataCallBack` | Callback; pass an empty function to clear it |

Notes:

- The callback runs on the PDO thread.
- Do not block in the callback and do not call SDO or
  `connect()` / `disconnect()` from it.
- Copy the data inside the callback if it must outlive the call; avoid
  time-consuming work.
- Exceptions thrown by the callback do not propagate outwards: the SDK catches
  and ignores them so that a user exception cannot terminate the PDO real-time
  thread. This mechanism only keeps the thread alive; it provides no error
  reporting. Do not use exceptions for control flow; log or set a flag inside
  the callback instead.

### 5.3 setErrorRxCallback

```cpp
void setErrorRxCallback(const ErrorRxCallBack& cb) const;
```

Registers or clears the error callback.

Error callback type:

```cpp
using ErrorRxCallBack =
    std::function<void(const ErrorInfo& error)>;
```

Parameters:

| **Parameter** | **Type**          | **Description**                           |
| ------------- | ----------------- | ----------------------------------------- |
| `cb`          | `ErrorRxCallBack` | Error callback; pass an empty function to clear it |

`ErrorInfo` fields:

| **Field**    | **Type**       | **Description**              |
| ------------ | -------------- | ---------------------------- |
| `code`       | `SysErrorCode` | Error code                   |
| `domain`     | `FaultDomain`  | Fault attribution            |
| `stage`      | `ConnectStage` | Stage where the error occurred |
| `message`    | `std::string`  | Short error description      |
| `detail`     | `std::string`  | Detailed diagnostics         |
| `remedy`     | `std::string`  | Suggested action             |
| `nativeCode` | `int`          | Native error code            |

Notes:

- The error callback runs synchronously on the **calling thread that triggered
  the error**, not on the PDO thread.
- Exceptions thrown by the callback are also caught and ignored by the SDK at
  the call site; they do not propagate out of the API call.
- `errorCode()` / `errorMessage()` describe the most recent failure and may be
  overwritten by later calls; read them immediately after a failed call.

### 5.4 getHandStatus

```cpp
virtual bool getHandStatus(DX21StatusRxData::PTR& out) const = 0;
```

Reads the most recent status snapshot.

Parameters:

| **Parameter** | **Type**                 | **Description** |
| ------------- | ------------------------ | --------------- |
| `out`         | `DX21StatusRxData::PTR&` | Output snapshot |

Returns: true when a snapshot is available.

Note: this returns the **most recently cached snapshot**. After the bus goes
silent (power off, cable unplugged), the same snapshot is still returned but
its values stop updating. To judge data freshness, check whether
`receiveTimestamp()` has stopped advancing, or use `pdoHealthy` from
`getDiagnostics()`.

### 5.5 setRealtimeResponse

```cpp
virtual bool setRealtimeResponse(uint16_t rateHz, bool enable);
```

Sets the status callback rate and enables or disables it.

Parameters:

| **Parameter** | **Type**   | **Description**                                         |
| ------------- | ---------- | ------------------------------------------------------- |
| `rateHz`      | `uint16_t` | Callback rate in Hz; the SDK clamps it to 100–1000 Hz    |
| `enable`      | `bool`     | true enables callbacks; false disables them             |

Returns: the hardware implementation returns true.

### 5.6 listen / isListening

```cpp
void listen(bool enable) const;
bool isListening() const;
```

Function:

- `listen(true)`: enables status callbacks;
- `listen(false)`: disables status callbacks;
- `isListening()`: queries the current callback state.

Disabling callbacks neither stops the PDO thread nor stops snapshot updates.

### 5.7 DX21StatusRxData Snapshot

```cpp
class DX21StatusRxData
{
public:
    using PTR = std::shared_ptr<DX21StatusRxData>;

    virtual HandSide side() const = 0;
    virtual int64_t receiveTimestamp() const = 0;

    virtual bool       hasJoint(JointId joint) const = 0;
    virtual JointState joint(JointId joint) const = 0;
};
```

Interface description:

| **Method**           | **Returns**  | **Description**                                          |
| -------------------- | ------------ | -------------------------------------------------------- |
| `side()`             | `HandSide`   | Left / right / unknown                                    |
| `receiveTimestamp()` | `int64_t`    | Receive time of the newest board frame in this snapshot (steady_clock microseconds); stops advancing when every board is silent |
| `hasJoint(joint)`    | `bool`       | Whether the joint index is valid                          |
| `joint(joint)`       | `JointState` | State of the joint; returns a default value for an invalid index |

`JointState` fields:

| **Field**            | **Type**  | **Description**                                    |
| -------------------- | --------- | -------------------------------------------------- |
| `online`             | `bool`    | Joint is online and its board delivered a frame within the last ~200 ms; joints of a silent board are reported offline |
| `overCurrent`        | `bool`    | Over-current                                       |
| `overTemp`           | `bool`    | Over-temperature                                   |
| `hallFault`          | `bool`    | Hall sensor fault                                  |
| `stall`              | `bool`    | Motor stall                                        |
| `angleError`         | `bool`    | Angle error                                        |
| `angle`              | `int16_t` | Semantic joint angle, 0.01°                        |
| `velocity`           | `int16_t` | Motor speed, rpm                                   |
| `current`            | `int16_t` | Motor current, mA                                  |
| `hall`               | `int16_t` | Hall value                                         |
| `anglePrimary`       | `int16_t` | Ang0, 0.01°                                        |
| `angleFollower`      | `int16_t` | Ang1, 0.01°; valid for distal joints only          |
| `hasFollower`        | `bool`    | Whether a second angle sensor exists               |
| `angleErrorPrimary`  | `bool`    | Ang0 angle error                                   |
| `angleErrorFollower` | `bool`    | Ang1 angle error                                   |

## 6. Control Modes

### 6.1 Mode Enumeration

```cpp
enum class handCtrlMode : uint8_t
{
    ZERO_TORQUE_MODE = 0x00,
    JOINT_POS_MODE   = 0x04,
    THREE_LOOP_MODE  = 0x06,
    MIT_CTRL_MODE    = 0x07,
};
```

| **Mode**           | **Value** | **Description**                         |
| ------------------ | --------- | --------------------------------------- |
| `ZERO_TORQUE_MODE` | 0x00      | Zero Torque; enabling joints is rejected |
| `JOINT_POS_MODE`   | 0x04      | Joint Position                          |
| `THREE_LOOP_MODE`  | 0x06      | Three-Loop                              |
| `MIT_CTRL_MODE`    | 0x07      | MIT control                             |

The control mode is hand-wide: both hand boards use the same mode.

### 6.2 setControlMode

```cpp
virtual bool setControlMode(handCtrlMode mode, bool force = false) = 0;
```

Sets the hand-wide control mode.

Parameters:

| **Parameter** | **Type**       | **Description**                                       |
| ------------- | -------------- | ----------------------------------------------------- |
| `mode`        | `handCtrlMode` | Target mode                                           |
| `force`       | `bool`         | true disables all joints before switching the mode    |

Returns: true on success, false on failure.

Error behavior:

- If joints are enabled and the mode differs while `force=false`, the call
  returns `MODE_CONFLICT`;
- On other failures, read `errorCode()` / `errorMessage()`.

### 6.3 getControlMode

```cpp
virtual bool getControlMode(handCtrlMode& mode) const = 0;
```

Reads the current hand-wide control mode.

## 7. Joint Control

### 7.1 Joint Enumeration

```cpp
enum class JointId : uint8_t
{
    ThumbDist = 0,
    ThumbMidd,
    ThumbProxSwng,
    ThumbProxFlex,

    IndexProxSwng,
    IndexProxFlex,
    IndexDistCoupled,

    MiddleProxSwng,
    MiddleProxFlex,
    MiddleDistCoupled,

    RingProxSwng,
    RingProxFlex,
    RingDistCoupled,

    LittleProxSwng,
    LittleProxFlex,
    LittleDistCoupled,

    Count
};
```

| **Joint**           | **Description**        |
| ------------------- | ---------------------- |
| `ThumbDist`         | Thumb distal           |
| `ThumbMidd`         | Thumb middle           |
| `ThumbProxSwng`     | Thumb proximal swing   |
| `ThumbProxFlex`     | Thumb proximal flex    |
| `IndexProxSwng`     | Index proximal swing   |
| `IndexProxFlex`     | Index proximal flex    |
| `IndexDistCoupled`  | Index coupled distal   |
| `MiddleProxSwng`    | Middle proximal swing  |
| `MiddleProxFlex`    | Middle proximal flex   |
| `MiddleDistCoupled` | Middle coupled distal  |
| `RingProxSwng`      | Ring proximal swing    |
| `RingProxFlex`      | Ring proximal flex     |
| `RingDistCoupled`   | Ring coupled distal    |
| `LittleProxSwng`    | Little proximal swing  |
| `LittleProxFlex`    | Little proximal flex   |
| `LittleDistCoupled` | Little coupled distal  |

Coupled joints must be enabled together; the SDK handles the coupling
automatically.

### 7.2 JointTarget

```cpp
struct JointTarget
{
    float    targetDeg = 0.0f;
    int16_t  speedRpm = 0;
    int8_t   currentMa = 0;
    int16_t  kp = 0;
    int16_t  kd = 0;
    bool     enable = false;
};
```

| **Field**   | **Type**  | **Description**                                              |
| ----------- | --------- | ------------------------------------------------------------ |
| `targetDeg` | `float`   | Target angle in degrees                                      |
| `speedRpm`  | `int16_t` | Target speed in rpm; in MIT this is the signed target velocity aim_spd |
| `currentMa` | `int8_t`  | Current limit in mA; in MIT this is the signed bias torque   |
| `kp`        | `int16_t` | Position gain, used depending on the mode                    |
| `kd`        | `int16_t` | Damping gain, used depending on the mode                     |
| `enable`    | `bool`    | Enable this joint (applied on every PDO frame)               |

Range conventions (the SDK clamps the target angle, speed and current to the
ranges below before sending; angles follow the joint limits in
[7.1](#71-jointid)):

| **Item** | **Position modes (JOINT_POS / THREE_LOOP)** | **MIT**                                      |
| -------- | ------------------------------------------- | -------------------------------------------- |
| Speed    | Thumb 0..15000 rpm; four fingers 0..25000 rpm | Thumb -15000..15000; four fingers -25000..25000 rpm |
| Current  | 0..120 mA                                    | -120..120 mA                                 |

Enable semantics: `enable` is carried in **every PDO frame**; the SDK does not
latch the enable state. A joint whose `enable` is false in a frame is disabled
for that frame. `setHandCommand()` treats the command as a complete frame;
`moveJoint()` keeps the enable bits of all other joints from their last command.

### 7.3 HandCommand

```cpp
struct HandCommand
{
    std::array<JointTarget, static_cast<size_t>(JointId::Count)> joints{};
};
```

| **Field** | **Type**                     | **Description**                     |
| --------- | ---------------------------- | ----------------------------------- |
| `joints`  | `std::array<JointTarget, 16>` | Joint targets indexed by `JointId` |

`setHandCommand()` treats the command as a complete frame: joints that are not
enabled are disabled.

### 7.4 setHandCommand

```cpp
virtual bool setHandCommand(const HandCommand& cmd) = 0;
```

Replaces the whole-hand command frame.

Parameters:

| **Parameter** | **Type**             | **Description**      |
| ------------- | -------------------- | -------------------- |
| `cmd`         | `const HandCommand&` | Complete hand targets |

Returns: true when the command is accepted.

Preconditions:

- A control connection is established;
- A non-Zero-Torque control mode is selected.

### 7.5 getHandCommand

```cpp
virtual bool getHandCommand(HandCommand& out) const = 0;
```

Reads the most recently accepted whole-hand command.

### 7.6 moveJoint

```cpp
virtual bool moveJoint(JointId joint, const JointTarget& target,
                       const JointTarget* coupledTarget = nullptr) = 0;
```

Updates a single joint while leaving all other joint commands unchanged.

Parameters:

| **Parameter**   | **Type**             | **Description**                                               |
| --------------- | -------------------- | ------------------------------------------------------------- |
| `joint`         | `JointId`            | Target joint                                                  |
| `target`        | `const JointTarget&` | New target for this joint                                     |
| `coupledTarget` | `const JointTarget*` | Partner target, default `nullptr`; required only for coupled joints in MIT mode |

Returns: true when the command is accepted.

Notes:

- `JOINT_POS` / `THREE_LOOP`: `coupledTarget` must be `nullptr`. The SDK holds
  the coupled partner at its current angle and reuses the main joint's
  speed/current/kp/kd. A non-null `coupledTarget` is rejected.
- `MIT_CTRL_MODE`: coupled joints require `coupledTarget`, otherwise the call
  fails; non-coupled joints pass `nullptr`.
- In MIT mode both the main joint and the partner are force-enabled. The
  partner's `kp`/`kd` come from `coupledTarget` and are not overwritten by the
  main joint.

Coupled joint pairs:

| **Joint**        | **Coupled joint** |
| ---------------- | ----------------- |
| `ThumbProxSwng`  | `ThumbProxFlex`   |
| `IndexProxSwng`  | `IndexProxFlex`   |
| `MiddleProxSwng` | `MiddleProxFlex`  |
| `RingProxSwng`   | `RingProxFlex`    |
| `LittleProxSwng` | `LittleProxFlex`  |

### 7.7 resetJoints

```cpp
bool resetJoints();
```

Sets all joint targets to 0 and enables them in the current control mode.

Behavior:

- Keeps the current speed, current, kp and kd settings;
- Returns `MODE_NOT_SET` in Zero Torque mode.

Returns: true on success.

### 7.8 emergencyStop

```cpp
virtual bool emergencyStop() = 0;
```

Switches to Zero Torque mode and clears the command slot.

Behavior:

- All joints are disabled;
- The connection is not closed;
- The connection remains usable.

Returns: true on success.

## 8. Pusher Control

### 8.1 Pusher Index

```cpp
enum class PusherId : uint8_t
{
    Pusher0 = 0,
    Pusher1 = 1,
    Count   = 2,
};
```

For either hand, the pusher on the thumb side is `Pusher0`; the pusher away
from the thumb is `Pusher1`.

### 8.2 Pusher State

```cpp
struct PusherState
{
    bool online = false;
    bool enabled = false;
    bool fault = false;
    bool targetReached = false;

    uint32_t mapped = 0;

    PusherMode mode = PusherMode::None;
    int8_t   modeRaw = 0;
    int32_t  pos = 0;
    int32_t  vel = 0;
    int16_t  torque = 0;
    int16_t  current = 0;
    int16_t  force = 0;
    int32_t  dcLinkVoltage = 0;
    int32_t  followingError = 0;
    uint16_t errorCode = 0;
    uint32_t alarmBits = 0;
    std::array<int16_t, 2> driveTemp{ 0, 0 };
    std::array<int16_t, 2> motorTemp{ 0, 0 };

    bool has(PusherField field) const noexcept;
};
```

| **Field**        | **Type**                 | **Description**                    |
| ---------------- | ------------------------ | ---------------------------------- |
| `online`         | `bool`                   | Pusher is online                   |
| `enabled`        | `bool`                   | Drive is enabled                   |
| `fault`          | `bool`                   | Drive fault                        |
| `targetReached`  | `bool`                   | Target reached                     |
| `mapped`         | `uint32_t`               | Bitmap of mapped PDO fields        |
| `mode`           | `PusherMode`             | Public mode mapping                |
| `modeRaw`        | `int8_t`                 | Raw drive mode value from 0x6061   |
| `pos`            | `int32_t`                | Actual position, µm                |
| `vel`            | `int32_t`                | Actual velocity, µm/s              |
| `torque`         | `int16_t`                | Actual torque, 0.1% of rated       |
| `current`        | `int16_t`                | Actual current, 0.1% of rated      |
| `force`          | `int16_t`                | Force sensor value, N              |
| `dcLinkVoltage`  | `int32_t`                | DC-link voltage, mV                |
| `followingError` | `int32_t`                | Following error, µm                |
| `errorCode`      | `uint16_t`               | Drive error code, 0x603F           |
| `alarmBits`      | `uint32_t`               | Alarm bitmap, 0x2201               |
| `driveTemp`      | `std::array<int16_t, 2>` | Drive temperature, 0.1 °C          |
| `motorTemp`      | `std::array<int16_t, 2>` | Motor temperature, 0.1 °C          |

`has(PusherField)` reports whether a PDO field is mapped.

### 8.3 Available Pusher Modes

```cpp
enum class PusherMode : int8_t
{
    None = 0x00,
    Csp  = 0x08,
    Csv  = 0x09,
};
```

| **Mode** | **Description**                                      |
| -------- | ---------------------------------------------------- |
| `None`   | Disabled / not set                                   |
| `Csp`    | Cyclic Synchronous Position; the SDK interpolates the target position |
| `Csv`    | Cyclic Synchronous Velocity; the SDK smooths the target velocity |

### 8.4 PusherCommand

```cpp
struct PusherCommand
{
    bool       enable = false;
    bool       faultReset = false;
    PusherMode mode = PusherMode::Csp;

    int32_t pos = 0;
    int32_t vel = 0;
};
```

| **Field**    | **Type**     | **Description**                              |
| ------------ | ------------ | -------------------------------------------- |
| `enable`     | `bool`       | Enable the pusher                            |
| `faultReset` | `bool`       | One-shot fault reset request                 |
| `mode`       | `PusherMode` | Public control mode                          |
| `pos`        | `int32_t`    | CSP target position, µm                      |
| `vel`        | `int32_t`    | CSP maximum speed / CSV target speed, µm/s   |

Mode and parameters:

| **Mode** | `pos`     | `vel`      | **Description**                                      |
| -------- | --------- | ---------- | ---------------------------------------------------- |
| `Csp`    | Required  | Optional   | Target position; `vel=0` uses the default maximum speed of 30000 µm/s |
| `Csv`    | Unused    | Required   | Target speed; `vel=0` stops the pusher               |

### 8.5 pusherCount

```cpp
uint8_t pusherCount() const;
```

Returns the number of detected pushers.

### 8.6 getPusherStatus

```cpp
bool getPusherStatus(PusherId pusher, PusherState& out) const;
```

Reads a pusher status snapshot.

Parameters:

| **Parameter** | **Type**       | **Description** |
| ------------- | -------------- | --------------- |
| `pusher`      | `PusherId`     | Pusher index    |
| `out`         | `PusherState&` | Output state    |

Returns: true on success.

### 8.7 setPusherCommand

```cpp
bool setPusherCommand(PusherId pusher, const PusherCommand& cmd);
```

Sends a pusher control command.

Parameters:

| **Parameter** | **Type**               | **Description**      |
| ------------- | ---------------------- | -------------------- |
| `pusher`      | `PusherId`             | Pusher index         |
| `cmd`         | `const PusherCommand&` | Public-mode command  |

Returns: true when the command is accepted.

Notes:

- Switching the mode resets the enable sequence; re-enable afterwards;
- `faultReset` is a one-shot request;
- When travel limits are valid, the target position is clamped to the limits.

### 8.8 getPusherCommand

```cpp
bool getPusherCommand(PusherId pusher, PusherCommand& out) const;
```

Reads the most recent public pusher command.

Returns: false when no command exists or the current mode is outside the public
API range.

### 8.9 movePusher

```cpp
bool movePusher(PusherId pusher,
                int32_t posUm,
                uint32_t speedUmPerS = 0);
```

Moves a pusher in CSP mode.

Parameters:

| **Parameter** | **Type**   | **Description**                                  |
| ------------- | ---------- | ------------------------------------------------ |
| `pusher`      | `PusherId` | Pusher index                                     |
| `posUm`       | `int32_t`  | Target position, µm                              |
| `speedUmPerS` | `uint32_t` | Maximum speed, µm/s; 0 uses the default of 30000 |

Returns: true when the command is accepted.

### 8.10 resetPusherFault

```cpp
bool resetPusherFault(PusherId pusher);
```

Requests a single pusher fault reset.

Returns: true when the request is accepted.

Note: the pusher is disabled during the reset and must be enabled again
afterwards.

## 9. Device Information and Temperature

### 9.1 getCtrlFirmwareVersion

```cpp
bool getCtrlFirmwareVersion(FingerPart part, FirmwareVersion& out);
```

Reads the firmware version of a CTRL device.

Parameters:

| **Parameter** | **Type**           | **Description**      |
| ------------- | ------------------ | -------------------- |
| `part`        | `FingerPart`       | Target device        |
| `out`         | `FirmwareVersion&` | Decoded version      |

Returns: true on success.

### 9.2 getEcFirmwareVersion

```cpp
bool getEcFirmwareVersion(HandModule module, FirmwareVersion& out);
```

Reads the firmware version of a hand-board EC.

Parameters:

| **Parameter** | **Type**           | **Description** |
| ------------- | ------------------ | --------------- |
| `module`      | `HandModule`       | Target board    |
| `out`         | `FirmwareVersion&` | Decoded version |

Returns: true on success.

### 9.3 FirmwareVersion

```cpp
struct FirmwareVersion
{
    bool    valid;
    uint8_t major;
    uint8_t minor;
    uint8_t patch;
};
```

| **Field** | **Description**                |
| --------- | ------------------------------ |
| `valid`   | Whether the version is valid   |
| `major`   | Major version                  |
| `minor`   | Minor version                  |
| `patch`   | Patch version                  |

Version helper functions:

```cpp
FirmwareVersion decodeVersion(uint16_t raw);
std::string firmwareVersionText(const FirmwareVersion& version);
```

### 9.4 getCurrentTemperature

```cpp
bool getCurrentTemperature(HandModule module, int16_t& centiCelsius);
```

Reads the current temperature of a hand-board EC.

Parameters:

| **Parameter**  | **Type**     | **Description**         |
| -------------- | ------------ | ----------------------- |
| `module`       | `HandModule` | Target board            |
| `centiCelsius` | `int16_t&`   | Temperature in 0.01 °C  |

Returns: true on success.

Each `HandModule` has one temperature sensor.

### 9.5 getSafeTemperature

```cpp
bool getSafeTemperature(FingerPart part, uint8_t& celsius);
```

Reads the protection temperature threshold of a device.

Parameters:

| **Parameter** | **Type**     | **Description**          |
| ------------- | ------------ | ------------------------ |
| `part`        | `FingerPart` | Target device            |
| `celsius`     | `uint8_t&`   | Threshold in °C          |

Returns: true on success; `celsius` is 0 on failure.

### 9.6 setSafeTemperature

```cpp
bool setSafeTemperature(FingerPart part, uint8_t celsius);
```

Sets the protection temperature threshold of a device.

Parameters:

| **Parameter** | **Type**     | **Description**                            |
| ------------- | ------------ | ------------------------------------------ |
| `part`        | `FingerPart` | Target device                              |
| `celsius`     | `uint8_t`    | Threshold in °C; values below 50 are rejected |

Returns: true on success.

### 9.7 readEcInfo

```cpp
bool readEcInfo(std::vector<EcInfo>& out);
```

Reads information from all EC hand boards.

Main `EcInfo` fields:

| **Field**  | **Type**       | **Description**                                        |
| ---------- | -------------- | ------------------------------------------------------ |
| `valid`    | `bool`         | Whether the information is valid                       |
| `module`   | `HandModule`   | Hand board                                             |
| `sysId`    | `uint16_t`     | Raw SYS_ID                                             |
| `appVer`   | `uint16_t`     | Raw application version; decode with `decodeVersion()` |
| `bootVer`  | `uint16_t`     | Raw boot version                                       |
| `hwVer`    | `uint16_t`     | Hardware version                                       |
| `testTime` | `uint16_t`     | Test timestamp                                         |
| `sn`       | `uint32_t`     | Raw EC serial number                                   |
| `serial`   | `SerialNumber` | Decoded serial; `valid=false` when unprogrammed        |
| `status`   | `uint16_t`     | EC status word                                         |
| `curTemp`  | `int16_t`      | Current temperature, 0.01 °C                           |
| `adminOn`  | `bool`         | Admin mode                                             |

### 9.8 readDeviceInfo

```cpp
bool readDeviceInfo(FingerPart part, DeviceInfo& out);
```

Reads information from a CTRL device.

Main `DeviceInfo` fields:

| **Field**     | **Type**       | **Description**                                  |
| ------------- | -------------- | ------------------------------------------------ |
| `valid`       | `bool`         | Whether the information is valid                 |
| `sysId`       | `uint16_t`     | Device SYS_ID                                    |
| `appVer`      | `uint16_t`     | Raw application version                          |
| `bootVer`     | `uint16_t`     | Raw boot version                                 |
| `hwVer`       | `uint16_t`     | Hardware version                                 |
| `testTime`    | `uint16_t`     | Test timestamp                                   |
| `appLen`      | `uint32_t`     | Application image length                         |
| `appCrc`      | `uint32_t`     | Application image CRC                            |
| `sn`          | `uint32_t`     | Raw device serial number                         |
| `serial`      | `SerialNumber` | Decoded serial; `valid=false` when unprogrammed  |
| `status`      | `uint16_t`     | Device status word                               |
| `curTemp`     | `int16_t`      | Current temperature, 0.01 °C                     |
| `procTemp`    | `uint16_t`     | Protection temperature, 0.01 °C                  |
| `iapFlag`     | `uint16_t`     | IAP/boot flag                                    |
| `angle0Zero0` | `uint16_t`     | Ang0 zero calibration, channel 0                 |
| `angle0Zero1` | `uint16_t`     | Ang0 zero calibration, channel 1                 |
| `angle1Zero0` | `uint16_t`     | Ang1 zero calibration, channel 0                 |
| `angle1Zero1` | `uint16_t`     | Ang1 zero calibration, channel 1                 |
| `ratedCur`    | `uint16_t`     | Rated current                                    |
| `ratedRpm`    | `uint16_t`     | Rated speed                                      |
| `ratedTemp`   | `uint16_t`     | Rated temperature                                |

`SerialNumber` fields:

| **Field** | **Type**      | **Description**                                                    |
| --------- | ------------- | ------------------------------------------------------------------ |
| `valid`   | `bool`        | Whether the serial number is valid                                 |
| `text`    | `std::string` | Text form `DX022-S-L-M-YYYYMMDDNNNN`; empty when `valid=false`     |

The serial number is decoded from the raw `sn`. `valid=false` when the raw value
is 0, the version/motor-type fields are inconsistent, the month/day is out of
range, or the date does not exist.

## 10. Tactile Sensing

### 10.1 TactilePart

```cpp
enum class TactilePart : uint8_t
{
    ThumbTip = 0,
    ThumbPad,
    IndexTip,
    IndexPad,
    MiddleTip,
    MiddlePad,
    RingTip,
    RingPad,
    LittleTip,
    LittlePad,
    Palm1,
    Palm2,
    Palm3,
    Palm4,

    ThumbForce,
    PalmForce,
    IndexMiddleForce,
    RingLittleForce,

    Count
};
```

| **Region**          | **Valid channels** |
| ------------------- | ------------------ |
| Finger tips / pads  | 30                 |
| Palm 1–4            | 24                 |
| `ThumbForce`        | 2                  |
| `PalmForce`         | 1                  |
| `IndexMiddleForce`  | 4                  |
| `RingLittleForce`   | 4                  |

### 10.2 TactileData

```cpp
struct TactileData
{
    std::array<uint16_t, 30> values{};
    uint8_t count = 0;
};
```

| **Field** | **Type**                   | **Description**   |
| --------- | -------------------------- | ----------------- |
| `values`  | `std::array<uint16_t, 30>` | Channel values    |
| `count`   | `uint8_t`                  | Number of valid channels |

### 10.3 getTactile

```cpp
bool getTactile(TactilePart part, TactileData& out) const;
```

Reads the latest tactile data of a region.

Parameters:

| **Parameter** | **Type**       | **Description**      |
| ------------- | -------------- | -------------------- |
| `part`        | `TactilePart`  | Tactile region       |
| `out`         | `TactileData&` | Output data          |

Returns: true when at least one frame has been received for that region.

Tactile frames rotate across regions; the SDK caches the latest data for each
region. `count` is the number of valid channels for the region.

## 11. Diagnostics and Errors

### 11.1 getDiagnostics

```cpp
bool getDiagnostics(HandDiagnostics& out) const;
```

Reads a runtime diagnostics snapshot.

`HandDiagnostics` fields:

| **Field**              | **Type**   | **Description**                             |
| ---------------------- | ---------- | ------------------------------------------- |
| `adapterAvailable`     | `bool`     | Adapter is open                             |
| `controlConnected`     | `bool`     | Control connection is active                |
| `maintenanceConnected` | `bool`     | Maintenance connection is active            |
| `pdoHealthy`           | `bool`     | Bus health / PDO normal flag |
| `expectedWkc`          | `uint16_t` | Expected working counter                    |
| `lastWkc`              | `uint16_t` | Raw WKC of the latest cycle (may occasionally be 0 for a single cycle during bus jitter) |

Note: `pdoHealthy` is the bus health / PDO normal flag; `lastWkc` is the raw
working counter of the latest cycle.

### 11.2 isPdoHealthy

```cpp
virtual bool isPdoHealthy() const = 0;
```

Returns: true when the bus is healthy and PDO is normal.

Use `getDiagnostics().lastWkc` for the raw latest-cycle value.

Note: this is a single-cycle instantaneous result. To judge sustained bus
health, follow the guidance in 11.1 and observe several consecutive cycles.

### 11.3 errorCode / errorMessage

```cpp
SysErrorCode errorCode() const;
std::string errorMessage() const;
```

Reads the most recent system-level error.

Notes:

- `errorCode()` returns the error code;
- `errorMessage()` returns a snapshot of the error description;
- Both are thread-safe snapshots readable from any thread, but they describe
  only the most recent failure. Later operations on any thread may overwrite the
  state, so read them immediately after a failed call.

### 11.4 Error Codes

Main `SysErrorCode` values:

| **Error code**              | **Description**                  |
| --------------------------- | -------------------------------- |
| `NONE`                      | No error                         |
| `ADAPTER_NA`                | Adapter not available            |
| `DEV_TYPE_MISMATCH`         | Device type mismatch             |
| `CONN_LOST`                 | Connection lost                  |
| `CONN_TIMEOUT`              | Connection timeout               |
| `BOOT_FAILURE`              | Boot failure                     |
| `PERMISSION_DENIED`         | Insufficient permissions         |
| `DEPENDENCY_MISSING`        | Missing dependency (e.g. Npcap)  |
| `INTERFACE_NOT_FOUND`       | Interface not found              |
| `NO_SLAVE_FOUND`            | No slave found                   |
| `PDO_LAYOUT_MISMATCH`       | PDO layout mismatch              |
| `PDO_UNHEALTHY`             | PDO unhealthy                    |
| `STATE_TRANSITION_FAILED`   | State transition failed          |
| `SDO_ABORT`                 | SDO abort                        |
| `SII_INVALID`               | Invalid SII                      |
| `UPGRADE_FAILED`            | Upgrade failed                   |
| `MAINTENANCE_BUSY`          | Maintenance connection busy      |
| `INTERNAL`                  | Internal SDK error               |
| `FIRMWARE_UPGRADE_REQUIRED` | Firmware upgrade required        |
| `MODE_CONFLICT`             | Control mode conflict            |
| `MODE_NOT_SET`              | Control mode not set             |

## 12. Device Operations

### 12.1 restartDevice

```cpp
bool restartDevice(FingerPart part);
```

Restarts a CTRL device.

Returns: true on success.

### 12.2 setFillLight

```cpp
bool setFillLight(uint8_t brightness);
```

Sets the fill-light brightness of the four-finger board EC.

Parameters:

| **Parameter** | **Type**  | **Description**                       |
| ------------- | --------- | ------------------------------------- |
| `brightness`  | `uint8_t` | 0 turns the light off; 255 is maximum |

Returns: true on success; false when no four-finger board is detected.

### 12.3 restartAllCtrl

```cpp
bool restartAllCtrl();
```

Disables and re-enables all CTRL devices.

Returns: true when every device was re-enabled successfully.

### 12.4 requestRestartAllEc

```cpp
void requestRestartAllEc();
```

Requests a restart of all EC hand boards.

Notes:

- The hand boards reset immediately;
- No SDO response is returned;
- The caller must reconnect afterwards.

## 13. Type and Enumeration Reference

### 13.1 HandSide

```cpp
enum class HandSide : uint8_t
{
    Unknown = 0,
    Left,
    Right,
};
```

### 13.2 HandModule

```cpp
enum class HandModule : uint8_t
{
    Thumb = 0,
    FourFinger,
    Unknown,
};
```

### 13.3 FingerPart

```cpp
enum class FingerPart : uint8_t
{
    ThumbDist = 0,
    ThumbProx,
    IndexProx,
    MiddleProx,
    RingProx,
    LittleProx,
    IndexMiddleDistal,
    RingLittleDistal,
    Count
};
```

### 13.4 PdoVersion

```cpp
enum class PdoVersion : uint8_t
{
    UNKNOWN = 0,
    V1_1 = 2,
};
```

### 13.5 ProductType / AdapterType

```cpp
enum class ProductType : int
{
    UNSUPPORTED = -1,
    DX021_PRO = 0,
};

enum class AdapterType : int
{
    UNKNOWN = -1,
    EC_SOEM = 1,
};
```

### 13.6 PusherField

`PusherField` is used by `PusherState::has()` to describe which fields are
available in the pusher PDO.

| **Field**     | **Bit** | **Description**              |
| ------------- | ------- | ---------------------------- |
| `Statusword`  | 0       | 0x6041 status word           |
| `ModeDisplay` | 1       | 0x6061 mode display          |
| `Position`    | 2       | 0x6064 actual position       |
| `Velocity`    | 3       | 0x606C actual velocity       |
| `Torque`      | 4       | 0x6077 actual torque         |
| `Current`     | 5       | 0x6078 actual current        |
| `Force`       | 6       | 0x300A force sensor value    |
| `DcLinkVolt`  | 7       | 0x6079 DC-link voltage       |
| `FollowErr`   | 8       | 0x60F4 following error       |
| `ErrorCode`   | 9       | 0x603F error code            |
| `AlarmBits`   | 10      | 0x2201 alarm bitmap          |
| `DriveTemp1`  | 11      | 0x3004 drive temperature 1   |
| `DriveTemp2`  | 12      | 0x3005 drive temperature 2   |
| `MotorTemp1`  | 13      | 0x3006 motor temperature 1   |
| `MotorTemp2`  | 14      | 0x3007 motor temperature 2   |

### 13.7 ConnectStage

| **Value**    | **Description**    |
| ------------ | ------------------ |
| `Idle`       | Idle               |
| `Init`       | Interface init     |
| `ConfigInit` | Slave configuration |
| `ConfigMap`  | PDO mapping        |
| `Identify`   | Board identification |
| `SafeOp`     | SAFE_OP            |
| `Op`         | OP                 |
| `Verify`     | Verification       |
| `Ready`      | Ready              |

## 14. Units

| **Data**                                               | **Unit**           |
| ------------------------------------------------------ | ------------------ |
| Joint angle                                            | 0.01°              |
| Joint target angle                                     | degrees            |
| Motor speed                                            | rpm                |
| Motor current                                          | mA                 |
| EC / device temperature                                | 0.01 °C            |
| Protection temperature (`getSafeTemperature` / `setSafeTemperature`) | °C |
| Pusher position                                        | µm                 |
| Pusher velocity                                        | µm/s               |
| Pusher torque / current                                | 0.1% of rated      |
| Pusher force (command)                                 | 0.1% of rated      |
| Pusher force (state)                                   | N                  |
| Tactile channel value                                  | raw sensor value   |

> Note: in MIT mode, speed and current (bias torque) are signed quantities; the
> units are the same as in the other modes.

## 15. Document Revision History

| **Date**   | **Version** | **Description** |
| ---------- | ----------- | --------------- |
| 2026-12-08 | 1.0.4       | Fixed: `DexHand` / `DexHand_Pro` can now be stack-allocated, explicitly destroyed and derived from (these usages previously failed to link). Aligned joint limits with the GUI (`IndexProxSwng` -6..25, `RingProxSwng` -25..6). `pdoHealthy` is now the bus health / PDO normal flag; single lost frames no longer cause false alarms. DateTimeUtils: conversion helpers now default to microseconds and gained by-value variants `timestamp_to_utc_tm` / `timestamp_to_loc_tm`. The legacy pointer helpers use thread-local storage: concurrent calls on different threads no longer interfere, but successive calls to the same function on one thread overwrite the previous result, and the returned pointer is valid only in the calling thread. Speed and current are now clamped to their protocol ranges as well. Public helpers `toString` were renamed to `sysErrorCodeText` / `firmwareVersionText`. C ABI remains 2. |
| 2026-12-07 | 1.0.3       | Initial release. |

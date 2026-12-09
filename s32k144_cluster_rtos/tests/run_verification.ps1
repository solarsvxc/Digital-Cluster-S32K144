$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$repo = Split-Path -Parent $root

Write-Host "=== [1/2] Running Host Unit Tests (MinGW GCC 13.1, -Wall -Wextra -Werror) ==="
$env:PATH = "D:\Qt\Tools\mingw1310_64\bin;$env:PATH"
$buildHost = Join-Path $root "tests\build_host"
New-Item -ItemType Directory -Force -Path $buildHost | Out-Null

$commonFlags = @(
    "-std=c99", "-Wall", "-Wextra", "-Werror", "-DUNIT_TEST",
    "-I$root\tests\stubs", "-I$root\tests\stubs\rtd", "-I$root\src"
)

& gcc @commonFlags "$root\src\can_protocol.c" "$root\tests\test_can_protocol.c" -o "$buildHost\test_can_protocol.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$buildHost\test_can_protocol.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& gcc @commonFlags "$root\src\alert_logic.c" "$root\tests\test_alert_logic.c" -o "$buildHost\test_alert_logic.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$buildHost\test_alert_logic.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& gcc @commonFlags "$root\tests\stubs\stub_freertos.c" "$root\src\vehicle_state.c" "$root\tests\test_vehicle_state.c" -o "$buildHost\test_vehicle_state.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$buildHost\test_vehicle_state.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& gcc @commonFlags `
    "$root\tests\stubs\stub_freertos.c" `
    "$root\tests\stubs\stub_rtd.c" `
    "$root\src\vehicle_state.c" `
    "$root\src\can_protocol.c" `
    "$root\src\alert_logic.c" `
    "$root\src\tasks\task_digital.c" `
    "$root\src\tasks\task_analog.c" `
    "$root\src\tasks\task_can.c" `
    "$root\src\tasks\task_alert.c" `
    "$root\src\tasks\task_supervisor.c" `
    "$root\src\main.c" `
    "$root\tests\test_task_logic.c" `
    -o "$buildHost\test_task_logic.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$buildHost\test_task_logic.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host ""
Write-Host "=== [2/2] Cross-Compiling ARM Cortex-M4F Target ELF (NXP GCC 11.4 + FreeRTOS + heap_4) ==="
$armBin = "D:\NXP\S32DS.3.6.10\S32DS\build_tools\gcc_v11.4\gcc-11.4-arm32-eabi\bin"
$rtos   = "D:\NXP\S32_SDK_S32K1xx_RTM_4.0.2\rtos\FreeRTOS_S32K\Source"
$ref    = Join-Path $repo "S32K144-Board-Learning-Material\Assignment\S32K144_Assignment_1"
$buildArm = Join-Path $root "tests\build_arm"
New-Item -ItemType Directory -Force -Path $buildArm | Out-Null

$env:PATH = "$armBin;$env:PATH"
$elfPath = Join-Path $buildArm "s32k144_cluster_rtos.elf"
$mapPath = Join-Path $buildArm "s32k144_cluster_rtos.map"

$armArgs = @(
    "-mcpu=cortex-m4", "-mthumb", "-mfpu=fpv4-sp-d16", "-mfloat-abi=hard",
    "-O1", "-g3", "-Wall", "-Wextra", "-Werror", "-ffunction-sections", "-fdata-sections",
    "-DCPU_S32K144HFT0VLLT", "-DSTART_FROM_FLASH",
    "-I$root\src",
    "-I$root\tests\stubs\rtd",
    "-I$rtos\include",
    "-I$rtos\portable\GCC\ARM_CM4F",
    "-I$ref\include",
    "$ref\Project_Settings\Startup_Code\startup_S32K144.S",
    "$ref\Project_Settings\Startup_Code\startup.c",
    "$ref\Project_Settings\Startup_Code\system_S32K144.c",
    "$rtos\tasks.c",
    "$rtos\queue.c",
    "$rtos\list.c",
    "$rtos\event_groups.c",
    "$rtos\portable\GCC\ARM_CM4F\port.c",
    "$rtos\portable\MemMang\heap_4.c",
    "$root\tests\stubs\stub_rtd.c",
    "$root\src\vehicle_state.c",
    "$root\src\can_protocol.c",
    "$root\src\alert_logic.c",
    "$root\src\tasks\task_digital.c",
    "$root\src\tasks\task_analog.c",
    "$root\src\tasks\task_can.c",
    "$root\src\tasks\task_alert.c",
    "$root\src\tasks\task_supervisor.c",
    "$root\src\main.c",
    "--specs=nosys.specs",
    "-Wl,--gc-sections",
    "-T$ref\Project_Settings\Linker_Files\S32K144_64_flash.ld",
    "-Wl,-Map,$mapPath",
    "-o", $elfPath
)

& arm-none-eabi-gcc @armArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& arm-none-eabi-size $elfPath

Write-Host ""
Write-Host "=== Memory Map Symbols (ucHeap, Vector Handlers, BSS Bounds) ==="
Select-String -Path $mapPath -Pattern "ucHeap|SVC_Handler|PendSV_Handler|SysTick_Handler|__bss_start__|__bss_end__" | ForEach-Object { $_.Line }

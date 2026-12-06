import subprocess
import select
import sys
import re
import socket
import struct

from pathlib import Path


BUILD_DIR = Path(sys.argv[1]).resolve()

LINUX_ECU = BUILD_DIR / "linux_ecu_sim"
RTOS_ECU = BUILD_DIR / "rtos_ecu_sim"

RECORD_PATTERN = (
    r"CAN RX: (-?\d+\.\d+)"
    r" m/s\^2"
    r" \| Throttle: (\d+)%"
    r" \| Brake: (\d+)%"
    r" \| Velocity: (\d+\.\d+)"
)


def start_rtos(cycles):

    process = subprocess.Popen(
        [str(RTOS_ECU), str(cycles)],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT
    )

    try:

        ready, _, _ = select.select(
            [process.stdout], [], [], 3
        )

        if not ready:
            raise RuntimeError("RTOS startup timeout")

        startup = process.stdout.readline().decode()

        print(startup, end="")

        assert "Ready" in startup, \
            "RTOS initialization failed"

        return process

    except BaseException:

        stop_process(process)
        raise


def run_linux(radar_values):

    command = [str(LINUX_ECU)]

    command.extend(
        str(value) for value in radar_values
    )

    result = subprocess.run(
        command,
        capture_output=True,
        text=True,
        timeout=5
    )

    print(result.stdout)
    print(result.stderr)

    assert result.returncode == 0, \
        "Linux ECU failed"


def collect_output(process):

    output, _ = process.communicate(timeout=8)

    output = output.decode()

    print(output)

    return process.returncode, output


def stop_process(process):

    if process.poll() is None:

        process.kill()
        process.communicate()


def validate_response(
    output,
    expected_requests,
    expected_velocities
):

    records = re.findall(
        RECORD_PATTERN,
        output
    )

    assert len(records) == len(expected_requests), \
        "Incorrect number of control cycles"

    assert len(records) == len(expected_velocities)

    for i, record in enumerate(records):

        request = float(record[0])
        throttle = int(record[1])
        brake = int(record[2])
        velocity = float(record[3])

        assert abs(
            request - expected_requests[i]
        ) < 0.001, \
            f"Acceleration mismatch: cycle {i}"

        assert abs(
            velocity - expected_velocities[i]
        ) < 0.001, \
            f"Velocity mismatch: cycle {i}"

        expected_throttle = (
            100 if request > 0 else 0
        )

        expected_brake = (
            100 if request < 0 else 0
        )

        assert throttle == expected_throttle, \
            f"Throttle mismatch: cycle {i}"

        assert brake == expected_brake, \
            f"Brake mismatch: cycle {i}"


def run_scenario(
    radar_values,
    expected_requests,
    expected_velocities
):

    rtos = start_rtos(len(radar_values))

    try:

        run_linux(radar_values)

        exit_code, output = collect_output(rtos)

        assert exit_code == 0, \
            "Unexpected RTOS fault"

        validate_response(
            output,
            expected_requests,
            expected_velocities
        )

        assert "Completed" in output

    finally:

        stop_process(rtos)


# ==========================================
# SYSTEM LEVEL SIL TESTS
# ==========================================

def clear_road():

    run_scenario(
        radar_values=[
            50, 50, 50, 50, 50
        ],
        expected_requests=[
            2, 2, 2, 2, 2
        ],
        expected_velocities=[
            0.2, 0.4, 0.6, 0.8, 1.0
        ]
    )


def obstacle_detected():

    run_scenario(
        radar_values=[
            50, 50, 50, 10, 10, 10
        ],
        expected_requests=[
            2, 2, 2, -5, -5, -5
        ],
        expected_velocities=[
            0.2, 0.4, 0.6, 0.1, 0.0, 0.0
        ]
    )


def obstacle_removed():

    run_scenario(
        radar_values=[
            50, 50, 10, 10, 50, 50
        ],
        expected_requests=[
            2, 2, -5, -5, 2, 2
        ],
        expected_velocities=[
            0.2, 0.4, 0.0, 0.0, 0.2, 0.4
        ]
    )


# ==========================================
# FAULT INJECTION TESTS
# ==========================================

def radar_failure():

    run_scenario(
        radar_values=[
            50, 50, -1, "nan", 50
        ],
        expected_requests=[
            2, 2, -5, -5, 2
        ],
        expected_velocities=[
            0.2, 0.4, 0.0, 0.0, 0.2
        ]
    )


def validate_fallback(exit_code, output):

    assert exit_code == 2, \
        "Watchdog exit code not received"

    assert "FAULT: CAN_TIMEOUT" in output

    expected_fallback = (
        "FALLBACK: Request: -5.0 m/s^2"
        " | Throttle: 0%"
        " | Brake: 100%"
        " | Velocity: 0.00 m/s"
    )

    assert expected_fallback in output, \
        "Incorrect fallback actuator response"


def communication_loss():

    # RTOS expects three messages.
    # Linux transmits only two.

    rtos = start_rtos(3)

    try:

        run_linux([50, 50])

        exit_code, output = collect_output(rtos)

        validate_response(
            output,
            [2, 2],
            [0.2, 0.4]
        )

        validate_fallback(exit_code, output)

    finally:

        stop_process(rtos)


def send_invalid_can_frame():

    # CAN ID 0x100, but invalid payload length.
    # Classical SocketCAN frame size: 16 bytes.

    frame = struct.pack(
        "=IB3x8s",
        0x100,
        1,
        b"\xC8"
    )

    with socket.socket(
        socket.AF_CAN,
        socket.SOCK_RAW,
        socket.CAN_RAW
    ) as can:

        can.bind(("vcan0",))

        assert can.send(frame) == len(frame)


def invalid_can_message():

    rtos = start_rtos(3)

    try:

        # Two valid messages followed
        # by one invalid CAN frame.

        run_linux([50, 50])

        send_invalid_can_frame()

        exit_code, output = collect_output(rtos)

        validate_response(
            output,
            [2, 2],
            [0.2, 0.4]
        )

        assert (
            "Invalid CAN frame rejected" in output
        ), "Invalid frame was not rejected"

        validate_fallback(exit_code, output)

    finally:

        stop_process(rtos)


# ==========================================
# TEST EXECUTION
# ==========================================

TESTS = {

    "clear_road": clear_road,

    "obstacle_detected": obstacle_detected,

    "obstacle_removed": obstacle_removed,

    "radar_failure": radar_failure,

    "communication_loss": communication_loss,

    "invalid_can_message": invalid_can_message
}


if __name__ == "__main__":

    scenario = sys.argv[2]

    print(f"Executing scenario: {scenario}")

    TESTS[scenario]()

    print(f"PASS: {scenario}")
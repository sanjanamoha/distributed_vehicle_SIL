import subprocess
import select
import sys
import re

from pathlib import Path


build_dir = Path(sys.argv[1]).resolve()

linux_exe = build_dir / "linux_ecu_sim"
rtos_exe = build_dir / "rtos_ecu_sim"


expected_requests = [
    2.0, 2.0, 2.0,
    -5.0, -5.0, -5.0,
    2.0
]

expected_velocities = [
    0.2, 0.4, 0.6,
    0.1, 0.0, 0.0,
    0.2
]


def test_can_integration():

    rtos = subprocess.Popen(
        [str(rtos_exe)],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT
    )

    try:

        # Wait until the receiving ECU is ready

        ready, _, _ = select.select(
            [rtos.stdout], [], [], 3
        )

        if not ready:
            raise RuntimeError(
                "FreeRTOS startup timeout"
            )

        startup = rtos.stdout.readline().decode()

        print(startup, end="")

        if "Ready" not in startup:
            raise RuntimeError(
                "FreeRTOS ECU failed to start"
            )

        # Start Linux ECU

        linux = subprocess.run(
            [str(linux_exe)],
            capture_output=True,
            text=True,
            timeout=5
        )

        print(linux.stdout)
        print(linux.stderr)

        assert linux.returncode == 0, \
            "Linux ECU execution failed"

        # Collect FreeRTOS ECU output

        output, _ = rtos.communicate(timeout=5)

        rtos_output = output.decode()

        print(rtos_output)

        assert rtos.returncode == 0, \
            "FreeRTOS ECU execution failed"

        # Parse received requests and velocities

        records = re.findall(
            r"CAN RX: (-?\d+\.\d+)"
            r" m/s\^2"
            r" \| Throttle: (\d+)%"
            r" \| Brake: (\d+)%"
            r" \| Velocity: (\d+\.\d+)",
            rtos_output
        )

        assert len(records) == 7, \
            "Incorrect CAN message count"

        for i, record in enumerate(records):

            request = float(record[0])
            throttle = int(record[1])
            brake = int(record[2])
            velocity = float(record[3])

            assert abs(
                request - expected_requests[i]
            ) < 0.001, \
                f"CAN request mismatch at step {i}"

            assert abs(
                velocity - expected_velocities[i]
            ) < 0.001, \
                f"Velocity mismatch at step {i}"

            expected_throttle = (
                100 if request > 0 else 0
            )

            expected_brake = (
                100 if request < 0 else 0
            )

            assert throttle == expected_throttle, \
                f"Throttle mismatch at step {i}"

            assert brake == expected_brake, \
                f"Brake mismatch at step {i}"

        print("CAN Integration Test: PASSED")

    finally:

        if rtos.poll() is None:
            rtos.kill()
            rtos.communicate()


if __name__ == "__main__":

    test_can_integration()
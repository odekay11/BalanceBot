"""Topics and message format, shared with src/gains_link.cpp."""
import math

TOPIC_SET = "balancebot/pid/set"      # GUI -> robot (retained)
TOPIC_STATE = "balancebot/pid/state"  # robot -> GUI (retained)
TOPIC_STATUS = "balancebot/status"    # "online" / "offline"

FLOAT32_MAX = 3.4028235e38  # the ESP32 stores gains as 32-bit floats


def format_gains(gains):
    return ",".join(f"{value:.7g}" for value in gains)


def parse_gains(text):
    """Return (kp, ki, kd), or raise ValueError."""
    values = tuple(float(part) for part in text.split(","))
    if len(values) != 3:
        raise ValueError("expected three values: kp,ki,kd")
    if not all(math.isfinite(v) and 0 <= v <= FLOAT32_MAX for v in values):
        raise ValueError("gains must be finite numbers, zero or more")
    return values


def gains_match(a, b):
    return all(math.isclose(x, y, rel_tol=1e-5, abs_tol=1e-9) for x, y in zip(a, b))

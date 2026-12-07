import ctypes
from pathlib import Path


class Vec3(ctypes.Structure):
    _fields_ = [("x", ctypes.c_double), ("y", ctypes.c_double), ("z", ctypes.c_double)]


class SensorInput(ctypes.Structure):
    _fields_ = [
        ("kind", ctypes.c_int),
        ("width", ctypes.c_int),
        ("height", ctypes.c_int),
        ("focus", Vec3),
        ("direction", Vec3),
        ("up", Vec3),
        ("angle", ctypes.c_double),
        ("horizontal_size", ctypes.c_double),
    ]


class SensorOutput(ctypes.Structure):
    _fields_ = [
        ("status", ctypes.c_int),
        ("u", ctypes.c_double),
        ("v", ctypes.c_double),
        ("distance", ctypes.c_double),
    ]


class ModelError(Exception):
    pass


def load_calculator():
    root = Path(__file__).resolve().parents[2]
    platform = "x64" if ctypes.sizeof(ctypes.c_void_p) == 8 else "Win32"
    candidates = [root / platform / name / "SensorModel.dll" for name in ("Release", "Debug")]
    libraries = [path for path in candidates if path.is_file()]
    if not libraries:
        raise ModelError(f"SensorModel.dll не найдена. Соберите решение для {platform}.")

    path = max(libraries, key=lambda library: library.stat().st_mtime)
    try:
        calculate = ctypes.CDLL(str(path)).calculate_scene
    except (OSError, AttributeError) as error:
        raise ModelError(f"Не удалось загрузить {path.parent.name}/SensorModel.dll. "
                         "Пересоберите проект SensorModel.") from error
    calculate.argtypes = [
        ctypes.POINTER(SensorInput), ctypes.c_int, ctypes.POINTER(Vec3),
        ctypes.POINTER(SensorOutput), ctypes.POINTER(Vec3), ctypes.POINTER(ctypes.c_double),
    ]
    calculate.restype = ctypes.c_int
    return calculate


calculator = None


def calculate_scene(sensors, point, restore):
    global calculator
    if calculator is None:
        calculator = load_calculator()

    count = len(sensors)
    inputs = (SensorInput * count)(*sensors)
    observations = (SensorOutput * count)()
    estimate = Vec3()
    error = ctypes.c_double()
    code = calculator(inputs, count, ctypes.byref(point), observations,
                      ctypes.byref(estimate) if restore else None,
                      ctypes.byref(error) if restore else None)
    if code == 0:
        return observations, estimate if restore else None, error.value if restore else None
    if code == 1:
        return observations, None, None
    if code == 2:
        raise ModelError("Вычислительная часть отклонила параметры сенсоров или точки.")
    raise ModelError("Вычислительная часть не смогла завершить расчёт.")

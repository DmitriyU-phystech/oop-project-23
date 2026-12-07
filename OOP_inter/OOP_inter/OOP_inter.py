import tkinter as tk
import math
import sensor_model


def message(text, error=False):
    result.config(text=text, fg="red" if error else "black")


def read_number(text, name):
    try:
        value = float(text.strip().replace(",", "."))
    except ValueError:
        raise ValueError(name + ": введите число.") from None
    if not math.isfinite(value):
        raise ValueError(name + ": число должно быть конечным (не nan или inf).")
    return value


def read_vector(text, name):
    parts = text.split()
    if len(parts) != 3:
        raise ValueError(name + ": введите три числа через пробел.")
    return tuple(read_number(part, name) for part in parts)


def name_exists(name, except_index=None):
    normalized_name = name.casefold()
    return any(index != except_index and data["Название"].casefold() == normalized_name
               for index, (_, data) in enumerate(sensors))


def read_sensor(kind, except_index=None):
    data = {name: entry.get().strip() for name, entry in fields.items()}
    try:
        if name_exists(data["Название"], except_index):
            raise ValueError(f'Название «{data["Название"]}» уже занято.')
        sensor_input(kind, data)
    except ValueError as error:
        message("Ошибка: " + str(error), error=True)
        return None
    return data


def read_size(text, name):
    try:
        size = int(text)
    except ValueError:
        raise ValueError(name + ": введите целое число от 2 до 100000.") from None
    if not 2 <= size <= 100000:
        raise ValueError(name + ": допустимы значения от 2 до 100000.")
    return size


def sensor_input(kind, data):
    if not data["Название"]:
        raise ValueError("Название: введите название сенсора.")
    width = read_size(data["Ширина кадра, пикс."], "Ширина кадра")
    height = read_size(data["Высота кадра, пикс."], "Высота кадра")
    direction = read_vector(data["Направление X Y Z"], "Направление")
    up = read_vector(data["Верх кадра X Y Z"], "Верх кадра")
    unit_vectors = []
    for vector, name in ((direction, "Направление"), (up, "Верх кадра")):
        length = math.hypot(*vector)
        if length == 0 or not math.isfinite(length):
            raise ValueError(name + ": вектор должен быть ненулевым и иметь конечную длину.")
        unit_vectors.append(tuple(value / length for value in vector))
    if abs(sum(a * b for a, b in zip(*unit_vectors))) > 1e-6:
        raise ValueError("Направление и верх кадра должны быть перпендикулярны.")

    kinds = {"Проективная камера": 0, "Удалённая камера": 1, "Дальномер": 2}
    focus = sensor_model.Vec3()
    angle = size = 0.0
    if kind == "Удалённая камера":
        size = read_number(data["Линейная ширина кадра"], "Линейная ширина кадра")
        if size <= 0:
            raise ValueError("Линейная ширина кадра должна быть больше нуля.")
    else:
        focus = sensor_model.Vec3(*read_vector(data["Фокус X Y Z"], "Фокус"))
        degrees = read_number(data["Горизонтальный угол, °"], "Горизонтальный угол")
        if not 0 < degrees < 180:
            raise ValueError("Горизонтальный угол должен быть больше 0° и меньше 180°.")
        angle = math.radians(degrees)
    return sensor_model.SensorInput(kinds[kind], width, height, focus,
                                   sensor_model.Vec3(*direction),
                                   sensor_model.Vec3(*up), angle, size)


def selected():
    indexes = sensor_list.curselection()
    if not indexes:
        message("Сначала выберите сенсор в списке.")
        return None
    return indexes[0]


def refresh(index=None):
    observations_list.delete(0, tk.END)
    sensor_list.delete(0, tk.END)
    for kind, data in sensors:
        sensor_list.insert(tk.END, kind + ": " + data["Название"])
    if index is not None:
        sensor_list.selection_set(index)


def suggest_next_name():
    global next_sensor_number
    next_sensor_number += 1
    while name_exists(f"Сенсор {next_sensor_number}"):
        next_sensor_number += 1
    entry = fields["Название"]
    entry.delete(0, tk.END)
    entry.insert(0, f"Сенсор {next_sensor_number}")


def add(kind):
    data = read_sensor(kind)
    if data is None:
        return
    sensors.append((kind, data))
    refresh()
    sensor_list.see(tk.END)
    suggest_next_name()
    message("Сенсор добавлен. Параметры сохранены только в памяти.")


def load(event=None):
    indexes = sensor_list.curselection()
    if indexes:
        kind, data = sensors[indexes[0]]
        for name, entry in fields.items():
            entry.delete(0, tk.END)
            entry.insert(0, data[name])


def change():
    index = selected()
    if index is not None:
        kind = sensors[index][0]
        data = read_sensor(kind, index)
        if data is None:
            return
        sensors[index] = (kind, data)
        refresh(index)
        message("Параметры выбранного сенсора изменены.")


def remove():
    index = selected()
    if index is not None:
        sensors.pop(index)
        refresh()
        message("Сенсор удалён из конфигурации.")


def project():
    calculate(False)


def restore():
    calculate(True)


def format_point(point):
    return f"({point.x:.6g}, {point.y:.6g}, {point.z:.6g})"


def calculate(restore_point):
    observations_list.delete(0, tk.END)
    if not sensors:
        message("Сначала добавьте хотя бы один сенсор.", error=True)
        return
    try:
        point = sensor_model.Vec3(*(read_number(entry.get(), "Координата " + name)
                                    for name, entry in zip("XYZ", point_fields)))
        inputs = [sensor_input(kind, data) for kind, data in sensors]
        observations, estimate, error = sensor_model.calculate_scene(inputs, point, restore_point)
    except (ValueError, sensor_model.ModelError) as error:
        message("Ошибка: " + str(error), error=True)
        return

    statuses = {1: "точка позади камеры", 2: "точка вне кадра", 3: "неверные параметры"}
    for index, (observation, (kind, data)) in enumerate(zip(observations, sensors), 1):
        if observation.status == 0:
            detail = f"кадр ({observation.u:.6g}, {observation.v:.6g})"
            if observation.distance >= 0:
                detail += f", расстояние {observation.distance:.6g}"
        else:
            detail = statuses.get(observation.status, "статус неизвестен")
        observations_list.insert(tk.END, f"{index}. {data['Название']} ({kind}): {detail}")

    summary = "Исходная точка: " + format_point(point)
    if not restore_point:
        visible = sum(observation.status == 0 for observation in observations)
        message(summary + f"\nВидят точку: {visible} из {len(sensors)}.")
    elif estimate is None:
        message(summary + "\nНедостаточно данных для однозначного восстановления.", error=True)
    else:
        message(summary + "\nВосстановленная точка: " + format_point(estimate)
                + f"\nПогрешность: {error:.6g}")


window = tk.Tk()
window.title("Вариант 23 — восстановление 3D-точки")

main = tk.Frame(window)
main.pack(padx=12, pady=12)
left = tk.Frame(main)
left.pack(side=tk.LEFT, anchor="n", padx=10)
right = tk.Frame(main)
right.pack(side=tk.LEFT, anchor="n", padx=10)

sensors = []
fields = {}
next_sensor_number = 1

tk.Label(left, text="Конфигурация сенсоров").pack()
sensor_list = tk.Listbox(left, width=36, height=11, exportselection=False)
sensor_list.pack(pady=5)
sensor_list.bind("<<ListboxSelect>>", load)
tk.Button(left, text="Удалить выбранный сенсор", command=remove).pack(fill=tk.X)

tk.Label(left, text="Исходная точка", pady=10).pack()
point_fields = []
for name in ("X", "Y", "Z"):
    row = tk.Frame(left)
    row.pack()
    tk.Label(row, text=name, width=3).pack(side=tk.LEFT)
    entry = tk.Entry(row, width=15)
    entry.insert(0, "0")
    entry.pack(side=tk.LEFT)
    point_fields.append(entry)

tk.Button(left, text="Построить проекции", command=project).pack(fill=tk.X, pady=8)
tk.Button(left, text="Восстановить точку", command=restore).pack(fill=tk.X)

tk.Label(right, text="Параметры сенсора").pack()
parameters = [
    ("Название", f"Сенсор {next_sensor_number}"),
    ("Фокус X Y Z", "0 -5 0"),
    ("Направление X Y Z", "0 1 0"),
    ("Верх кадра X Y Z", "0 0 1"),
    ("Ширина кадра, пикс.", "640"),
    ("Высота кадра, пикс.", "480"),
    ("Горизонтальный угол, °", "60"),
    ("Линейная ширина кадра", "10")
]
for name, value in parameters:
    row = tk.Frame(right)
    row.pack(fill=tk.X, pady=2)
    tk.Label(row, text=name, width=27, anchor="w").pack(side=tk.LEFT)
    entry = tk.Entry(row, width=22)
    entry.insert(0, value)
    entry.pack(side=tk.LEFT)
    fields[name] = entry

tk.Label(right, text="Векторы вводятся тремя числами через пробел.\n"
         "Дробная часть — через точку или запятую.\n"
         "Проективная камера и дальномер: линейная ширина не используется.\n"
         "Удалённая камера: фокус и угол не используются.",
         justify=tk.LEFT).pack(pady=8)
tk.Button(right, text="Добавить проективную камеру",
          command=lambda: add("Проективная камера")).pack(fill=tk.X)
tk.Button(right, text="Добавить бесконечно удалённую камеру",
          command=lambda: add("Удалённая камера")).pack(fill=tk.X)
tk.Button(right, text="Добавить дальномер",
          command=lambda: add("Дальномер")).pack(fill=tk.X)
tk.Button(right, text="Применить изменения",
          command=change).pack(fill=tk.X, pady=8)

tk.Label(window, text="Наблюдения сенсоров").pack(anchor="w", padx=22)
output = tk.Frame(window)
output.pack(fill=tk.BOTH, expand=True, padx=22)
observations_list = tk.Listbox(output, height=5)
vertical_scroll = tk.Scrollbar(output, command=observations_list.yview)
horizontal_scroll = tk.Scrollbar(output, orient=tk.HORIZONTAL, command=observations_list.xview)
observations_list.configure(yscrollcommand=vertical_scroll.set, xscrollcommand=horizontal_scroll.set)
horizontal_scroll.pack(side=tk.BOTTOM, fill=tk.X)
vertical_scroll.pack(side=tk.RIGHT, fill=tk.Y)
observations_list.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

result = tk.Label(window, text="Добавьте сенсор и укажите исходную точку.",
                  wraplength=540, justify=tk.LEFT, anchor="w", height=4)
result.pack(fill=tk.X, padx=22, pady=4)
tk.Button(window, text="Выход", command=window.destroy).pack(pady=8)
window.mainloop()

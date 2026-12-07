"""Проверка формы пятого этапа и её связи с DLL в седьмом этапе.

Запуск из любой папки: python docs/stage5/verify_stage5.py
Нужны собранная SensorModel.dll, Python 3 с Tkinter и графическая сессия.
Исходный файл не изменяется; блокирующий mainloop заменяется только на время
загрузки, затем восстанавливается. События обрабатываются через update().
"""

from pathlib import Path
import math
import runpy
import sys
from tempfile import TemporaryDirectory
import tkinter as tk


source = Path(__file__).resolve().parents[2] / "OOP_inter/OOP_inter/OOP_inter.py"
sys.path.insert(0, str(source.parent))
compile(source.read_text(encoding="utf-8-sig"), str(source), "exec")
old_mainloop = tk.Misc.mainloop
tk.Misc.mainloop = lambda self, n=0: self.update()
try:
    app = runpy.run_path(str(source))
finally:
    tk.Misc.mainloop = old_mainloop

window = app["window"]
errors = []
window.report_callback_exception = lambda *args: errors.append(args)
checks = 0


def check(condition, name):
    global checks
    if not condition:
        raise AssertionError(name)
    checks += 1
    print("PASS:", name)


def widgets(parent):
    for child in parent.winfo_children():
        yield child
        yield from widgets(child)


buttons = {w.cget("text"): w for w in widgets(window) if isinstance(w, tk.Button)}


def click(text):
    buttons[text].invoke()
    window.update()
    if errors:
        raise AssertionError(errors)


def set_entry(entry, text):
    entry.delete(0, tk.END)
    entry.insert(0, text)


def notice():
    return app["result"].cget("text")


try:
    window.update()
    check(len(app["fields"]) == 8 and len(app["point_fields"]) == 3,
          "8 sensor fields and XYZ fields created")
    check(len(buttons) == 8, "all 8 scenario buttons created")
    check(app["selected"]() is None, "empty selection returns None")
    click("Применить изменения")
    click("Удалить выбранный сенсор")
    check(not app["sensors"] and "выберите" in notice(), "empty edit/delete guarded")
    click("Построить проекции")
    check("хотя бы один" in notice(), "empty configuration projection guarded")
    click("Восстановить точку")
    check("хотя бы один" in notice(), "empty configuration restoration guarded")
    kinds = ("Проективная камера", "Удалённая камера", "Дальномер")
    labels = ("Добавить проективную камеру",
              "Добавить бесконечно удалённую камеру", "Добавить дальномер")
    expected_names = ("Сенсор 1", "Сенсор 4", "Сенсор 3")
    next_names = ("Сенсор 2", "Сенсор 3", "Сенсор 5")
    for index, (kind, label) in enumerate(zip(kinds, labels)):
        if index == 1:
            set_entry(app["fields"]["Название"], expected_names[index])
        click(label)
        check(app["sensors"][index][0] == kind
              and app["sensors"][index][1]["Название"] == expected_names[index]
              and app["fields"]["Название"].get() == next_names[index]
              and not app["sensor_list"].curselection(),
              "add and suggest the next available name: " + kind)
    check(app["sensor_list"].size() == 3, "list contains all sensor types")
    set_entry(app["fields"]["Название"], "  сенсор 1  ")
    click(labels[2])
    check(len(app["sensors"]) == 3 and "уже занято" in notice()
          and app["result"].cget("fg") == "red", "duplicate add ignores case and outer spaces")
    app["sensor_list"].selection_clear(0, tk.END)
    app["sensor_list"].selection_set(0)
    app["sensor_list"].event_generate("<<ListboxSelect>>")
    window.update()
    check(app["fields"]["Название"].get() == "Сенсор 1", "selection event loads saved data")
    check(app["selected"]() == 0, "index zero is a valid selection")
    set_entry(app["fields"]["Название"], "Сенсор 4")
    click("Применить изменения")
    check(app["sensors"][0][1]["Название"] == "Сенсор 1" and "уже занято" in notice(),
          "duplicate rename preserves the original sensor")
    set_entry(app["fields"]["Название"], "Renamed")
    set_entry(app["fields"]["Фокус X Y Z"], "1 2 3")
    click("Применить изменения")
    check(app["sensors"][0][0] == kinds[0]
          and app["sensors"][0][1]["Название"] == "Renamed"
          and app["sensors"][0][1]["Фокус X Y Z"] == "1 2 3"
          and app["sensor_list"].get(0) == kinds[0] + ": Renamed",
          "edit updates data and list, preserves type")
    check(app["sensors"][1][1]["Название"] == "Сенсор 4", "editing does not change another sensor")
    for entry, value in zip(app["point_fields"], ("1", "2", "3")):
        set_entry(entry, value)
    click("Построить проекции")
    rows = app["observations_list"].get(0, tk.END)
    check("(1, 2, 3)" in notice() and "Видят точку: 2 из 3" in notice()
          and len(rows) == 3 and "позади камеры" in rows[0]
          and "кадр (256, 432)" in rows[1] and "расстояние 7.68115" in rows[2],
          "projection displays native observations for all three sensors")
    click("Восстановить точку")
    check("Восстановленная точка: (1, 2, 3)" in notice() and "Погрешность:" in notice(),
          "restoration displays native coordinates and error")
    before_edit = app["sensors"][0][1].copy()
    set_entry(app["fields"]["Ширина кадра, пикс."], "not-a-number")
    click("Применить изменения")
    check(app["sensors"][0][1] == before_edit and "Ширина" in notice()
          and app["result"].cget("fg") == "red",
          "invalid edit shows red field error and preserves saved data")
    for name, value in before_edit.items():
        set_entry(app["fields"][name], value)
    invalid_inputs = (
        ("Название", "   ", labels[0], "Название"),
        ("Ширина кадра, пикс.", "640.5", labels[0], "Ширина"),
        ("Ширина кадра, пикс.", "1", labels[0], "Ширина"),
        ("Ширина кадра, пикс.", "100001", labels[0], "Ширина"),
        ("Высота кадра, пикс.", "0", labels[0], "Высота"),
        ("Высота кадра, пикс.", "", labels[0], "Высота"),
        ("Направление X Y Z", "0 1", labels[0], "Направление"),
        ("Направление X Y Z", "0 0 0", labels[0], "Направление"),
        ("Направление X Y Z", "0 inf 0", labels[0], "Направление"),
        ("Верх кадра X Y Z", "0 0 0", labels[0], "Верх кадра"),
        ("Верх кадра X Y Z", "0 1 0", labels[0], "перпендикулярны"),
        ("Фокус X Y Z", "0 nan 0", labels[0], "Фокус"),
        ("Горизонтальный угол, °", "0", labels[0], "угол"),
        ("Горизонтальный угол, °", "180", labels[2], "угол"),
        ("Горизонтальный угол, °", "inf", labels[2], "угол"),
        ("Линейная ширина кадра", "-1", labels[1], "Линейная ширина"),
        ("Линейная ширина кадра", "nan", labels[1], "Линейная ширина"),
    )
    new_sensor_name = "Сенсор 5"
    for name, value, button, expected in invalid_inputs:
        set_entry(app["fields"]["Название"], new_sensor_name)
        set_entry(app["fields"][name], value)
        snapshot = [(kind, data.copy()) for kind, data in app["sensors"]]
        click(button)
        check(snapshot == app["sensors"] and app["sensor_list"].size() == 3
              and notice().startswith("Ошибка:") and expected in notice(),
              "invalid addition rejected: " + name + " = " + repr(value))
        set_entry(app["fields"][name], before_edit[name])
    # Неиспользуемые поля не должны мешать созданию выбранного вида сенсора.
    for kind in kinds:
        for name, value in before_edit.items():
            set_entry(app["fields"][name], value)
        ignored = (("Фокус X Y Z", "Горизонтальный угол, °")
                   if kind == kinds[1] else ("Линейная ширина кадра",))
        for name in ignored:
            set_entry(app["fields"][name], "unused")
        set_entry(app["fields"]["Название"], new_sensor_name)
        check(app["read_sensor"](kind) is not None, "unused fields ignored: " + kind)
    for name, value in before_edit.items():
        set_entry(app["fields"][name], value)
    set_entry(app["fields"]["Горизонтальный угол, °"], "60,5")
    set_entry(app["fields"]["Фокус X Y Z"], "1,5 2 3")
    click("Применить изменения")
    check(app["sensors"][0][1]["Фокус X Y Z"] == "1,5 2 3"
          and app["result"].cget("fg") == "black", "decimal commas accepted and success clears red error")
    assert math.isclose(app["sensor_input"](*app["sensors"][0]).angle, math.pi * 60.5 / 180)
    for index, value in enumerate(("bad", "nan", "inf")):
        set_entry(app["point_fields"][index], value)
        for button in ("Построить проекции", "Восстановить точку"):
            click(button)
            check("Ошибка: Координата " + "XYZ"[index] in notice(),
                  "invalid point rejected: " + "XYZ"[index] + " / " + button)
        set_entry(app["point_fields"][index], str(index + 1))
    set_entry(app["point_fields"][0], "1,5")
    click("Построить проекции")
    check("Исходная точка: (1.5, 2, 3)" in notice() and app["result"].cget("fg") == "black",
          "valid point after errors accepted")
    click("Удалить выбранный сенсор")
    check(len(app["sensors"]) == 2 and app["sensors"][0][0] == kinds[1]
          and app["sensor_list"].size() == 2, "delete updates data and list")
    app["sensor_list"].selection_clear(0, tk.END)
    snapshot = [(kind, data.copy()) for kind, data in app["sensors"]]
    click("Применить изменения")
    click("Удалить выбранный сенсор")
    check(snapshot == app["sensors"], "no-selection actions preserve nonempty configuration")

    app["sensor_list"].selection_set(0)
    click("Удалить выбранный сенсор")
    click("Восстановить точку")
    check("Восстановленная точка: (1.5, 2, 3)" in notice()
          and app["observations_list"].size() == 1, "one rangefinder restores the point through the UI")

    set_entry(app["point_fields"][1], "-100")
    click("Восстановить точку")
    check("Недостаточно данных" in notice() and app["result"].cget("fg") == "red"
          and "позади камеры" in app["observations_list"].get(0),
          "insufficient native observations are reported in the interface")
    set_entry(app["point_fields"][1], "2")

    model = app["sensor_model"]
    original_path, original_calculator = model.__file__, model.calculator
    with TemporaryDirectory() as folder:
        try:
            model.__file__ = str(Path(folder) / "OOP_inter/OOP_inter/sensor_model.py")
            model.calculator = None
            click("Построить проекции")
            check("SensorModel.dll не найдена" in notice() and app["result"].cget("fg") == "red"
                  and app["observations_list"].size() == 0, "missing DLL is reported in the interface")
        finally:
            model.__file__, model.calculator = original_path, original_calculator
    click("Восстановить точку")
    check("Восстановленная точка: (1.5, 2, 3)" in notice(),
          "valid request succeeds after the missing DLL test")

    app["sensor_list"].selection_set(0)
    app["sensor_list"].event_generate("<<ListboxSelect>>")
    window.update()
    set_entry(app["fields"]["Горизонтальный угол, °"], "90")
    click("Применить изменения")
    for entry, value in zip(app["point_fields"], ("1", "0", "0")):
        set_entry(entry, value)
    click("Построить проекции")
    check("кадр (256, 240)" in app["observations_list"].get(0),
          "90 degree horizontal angle reaches the DLL in radians")
    check(not errors, "no callback exceptions")
    click("Выход")
    try:
        window.winfo_exists()
    except tk.TclError:
        closed = True
    else:
        closed = False
    check(closed, "exit destroys root window")
    print("TOTAL:", checks, "checks passed")
finally:
    try:
        window.destroy()
    except tk.TclError:
        pass

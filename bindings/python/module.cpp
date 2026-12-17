#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "jpl_c.h"
#include <cstring>
#include <memory>

namespace {
constexpr const char* CAPSULE_NAME = "jpl_ephemeris.context";

/*----------------------------------------------------------------------*/
// Держит контекст в капсуле Python без глобального набора эфемерид.
void destroy_context(PyObject* capsule) {
    jpl_destroy(static_cast<jpl_context*>(PyCapsule_GetPointer(capsule, CAPSULE_NAME)));
}

// Извлекает контекст с проверкой типа капсулы.
jpl_context* get_context(PyObject* capsule) {
    return static_cast<jpl_context*>(PyCapsule_GetPointer(capsule, CAPSULE_NAME));
}

// Преобразует код ошибки C ABI в исключение Python.
PyObject* raise_error(int status = 1) {
    PyErr_SetString(status == 2 ? PyExc_LookupError : PyExc_RuntimeError, jpl_last_error());
    return nullptr;
}

// Параметры задаются на время жизни контекста.
PyObject* create_context(PyObject*, PyObject* args) {
    jpl_options options{1, 1, 1, 1, 20, 5};
    PyObject* flags[4] = {Py_True, Py_True, Py_True, Py_True};
    if (!PyArg_ParseTuple(args, "|OOOOdd", &flags[0], &flags[1], &flags[2],
                          &flags[3], &options.slow_step_minutes, &options.fast_step_minutes)) {
        return nullptr;
    }
    for (auto* flag : flags) {
        if (!PyBool_Check(flag)) {
            PyErr_SetString(PyExc_TypeError, "calculation flags must be bool");
            return nullptr;
        }
    }
    options.light_time = flags[0] == Py_True;
    options.solar_deflection = flags[1] == Py_True;
    options.aberration = flags[2] == Py_True;
    options.nutation = flags[3] == Py_True;
    auto* context = jpl_create(&options);
    if (!context) {
        return raise_error();
    }
    auto* capsule = PyCapsule_New(context, CAPSULE_NAME, destroy_context);
    if (!capsule) jpl_destroy(context);
    return capsule;
}

// Подключает BSP к существующему контексту.
PyObject* load_kernel(PyObject*, PyObject* args) {
    PyObject* capsule;
    const char* path;
    unsigned long long limit = 128ull * 1024 * 1024;
    PyObject* memory_limit = nullptr;
    if (!PyArg_ParseTuple(args, "Os|O", &capsule, &path, &memory_limit)) {
        return nullptr;
    }
    if (memory_limit) {
        if (!PyLong_Check(memory_limit) || PyBool_Check(memory_limit)) {
            PyErr_SetString(PyExc_TypeError, "memory_limit must be an integer");
            return nullptr;
        }
        limit = PyLong_AsUnsignedLongLong(memory_limit);
        if (PyErr_Occurred()) {
            return nullptr;
        }
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }
    const int status = jpl_load(context, path, limit);
    if (status) {
        return raise_error(status);
    }
    Py_RETURN_NONE;
}

// Барицентрический вектор, ET в секундах.
PyObject* state(PyObject*, PyObject* args) {
    PyObject* capsule;
    int target;
    double epoch, output[6];
    if (!PyArg_ParseTuple(args, "Oid", &capsule, &target, &epoch)) {
        return nullptr;
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }
    const int status = jpl_state(context, target, epoch, output);
    if (status) {
        return raise_error(status);
    }
    return Py_BuildValue("(dddddd)", output[0], output[1], output[2], output[3], output[4], output[5]);
}

// Геоцентрические углы и ретроградность, дата в TT.
PyObject* calculate(PyObject*, PyObject* args) {
    PyObject* capsule;
    int target;
    double jd;
    jpl_coordinates output{};
    if (!PyArg_ParseTuple(args, "Oid", &capsule, &target, &jd)) {
        return nullptr;
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }
    const int status = jpl_calculate(context, target, jd, &output);
    if (status) {
        return raise_error(status);
    }
    return Py_BuildValue("{s:d,s:d,s:d,s:d,s:O}", "longitude", output.longitude, "latitude", output.latitude,
                         "declination", output.declination, "speed", output.speed,
                         "retrograde", output.retrograde ? Py_True : Py_False);
}

/*----------------------------------------------------------------------*/
// Проверяет одномерный список и удерживает строки аргумента до конца вызова.
bool read_names(PyObject* sequence, const char** names, size_t& count) {
    if (!PyList_Check(sequence) && !PyTuple_Check(sequence)) {
        PyErr_SetString(PyExc_TypeError, "names must be a list or tuple of strings");
        return false;
    }
    const Py_ssize_t length = PySequence_Size(sequence);
    if (length < 1 || length > JPL_STANDARD_BODY_COUNT) {
        PyErr_SetString(PyExc_ValueError, "body list must contain 1..18 names");
        return false;
    }
    count = static_cast<size_t>(length);
    for (size_t index = 0; index < count; ++index) {
        PyObject* name = PyList_Check(sequence) ? PyList_GetItem(sequence, index) : PyTuple_GetItem(sequence, index);
        Py_ssize_t byte_count = 0;
        if (!name || !PyUnicode_Check(name)) {
            PyErr_SetString(PyExc_TypeError, "body name must be a string");
            return false;
        }
        names[index] = PyUnicode_AsUTF8AndSize(name, &byte_count);
        if (!names[index]) {
            return false;
        }
        if (std::memchr(names[index], 0, static_cast<size_t>(byte_count))) {
            PyErr_SetString(PyExc_ValueError, "embedded null in body name");
            return false;
        }
    }
    return true;
}

// Преобразует пакет в словарь без промежуточного разбора JSON.
PyObject* batch_to_dict(const jpl_named_coordinates* objects, size_t count) {
    PyObject* result = PyDict_New();
    if (!result) {
        return nullptr;
    }
    for (size_t index = 0; index < count; ++index) {
        const auto& value = objects[index].value;
        PyObject* point = Py_BuildValue("{s:d,s:d,s:d,s:d,s:O}",
            "longitude", value.longitude, "latitude", value.latitude,
            "declination", value.declination, "speed", value.speed,
            "retrograde", value.retrograde ? Py_True : Py_False);
        if (!point || PyDict_SetItemString(result, objects[index].name, point) < 0) {
            Py_XDECREF(point);
            Py_DECREF(result);
            return nullptr;
        }
        Py_DECREF(point);
    }
    return result;
}

/*----------------------------------------------------------------------*/
// Один нативный вызов для полного или выборочного запроса.
PyObject* calculate_batch(PyObject* args, bool selected, bool as_json) {
    PyObject* capsule;
    PyObject* sequence = nullptr;
    double jd_tt;
    const char* names[JPL_STANDARD_BODY_COUNT]{};
    size_t count = JPL_STANDARD_BODY_COUNT;
    jpl_named_coordinates objects[JPL_STANDARD_BODY_COUNT]{};
    char* json = nullptr;
    int status;

    if (selected) {
        if (!PyArg_ParseTuple(args, "OOd", &capsule, &sequence, &jd_tt) ||
            !read_names(sequence, names, count)) {
            return nullptr;
        }
    } else if (!PyArg_ParseTuple(args, "Od", &capsule, &jd_tt)) {
        return nullptr;
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }

    /*----------------------------------------------------------------------*/
    // JSON принадлежит C ABI до освобождения в исходном модуле.
    if (as_json) {
        status = selected ? jpl_calculate_selected_json(context, jd_tt, names, count, &json)
                          : jpl_calculate_all_json(context, jd_tt, &json);
        if (status) {
            return raise_error(status);
        }
        std::unique_ptr<char, decltype(&jpl_free_json)> owner(json, jpl_free_json);
        return PyUnicode_FromString(owner.get());
    }

    /*----------------------------------------------------------------------*/
    // Структурированный ответ строится только после успешного расчёта.
    status = selected ? jpl_calculate_selected(context, jd_tt, names, count, objects, count)
                      : jpl_calculate_all(context, jd_tt, objects, count);
    if (status) {
        return raise_error(status);
    }
    return batch_to_dict(objects, count);
}

// Возвращает выбранные объекты.
PyObject* calculate_selected(PyObject*, PyObject* args) {
    return calculate_batch(args, true, false);
}

// Возвращает выбранные объекты как JSON.
PyObject* calculate_selected_json(PyObject*, PyObject* args) {
    return calculate_batch(args, true, true);
}

// Возвращает все стандартные объекты.
PyObject* calculate_all(PyObject*, PyObject* args) {
    return calculate_batch(args, false, false);
}

// Возвращает полный JSON.
PyObject* calculate_all_json(PyObject*, PyObject* args) {
    return calculate_batch(args, false, true);
}

// Предварительная проверка покрытия.
PyObject* require_coverage(PyObject*, PyObject* args) {
    PyObject* capsule;
    int target;
    double start, stop;
    if (!PyArg_ParseTuple(args, "Oidd", &capsule, &target, &start, &stop)) {
        return nullptr;
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }
    const int status = jpl_require_coverage(context,target,start,stop);
    if (status) {
        return raise_error(status);
    }
    Py_RETURN_NONE;
}

// Проверяет покрытие расчёта с учётом временных поправок.
PyObject* require_calculation_coverage(PyObject*, PyObject* args) {
    PyObject* capsule;
    int target;
    double start, stop;
    if (!PyArg_ParseTuple(args, "Oidd", &capsule, &target, &start, &stop)) {
        return nullptr;
    }
    auto* context = get_context(capsule);
    if (!context) {
        return nullptr;
    }
    const int status = jpl_require_calculation_coverage(context, target, start, stop);
    if (status) {
        return raise_error(status);
    }
    Py_RETURN_NONE;
}

// Указывает фактическую модель ориентации.
PyObject* orientation_model(PyObject*, PyObject*) {
    return PyUnicode_FromString(jpl_orientation_model());
}

PyMethodDef methods[] = {
    {"create_context", create_context, METH_VARARGS, nullptr},
    {"load_kernel", load_kernel, METH_VARARGS, nullptr},
    {"state", state, METH_VARARGS, nullptr},
    {"calculate", calculate, METH_VARARGS, nullptr},
    {"calculate_selected", calculate_selected, METH_VARARGS, nullptr},
    {"calculate_selected_json", calculate_selected_json, METH_VARARGS, nullptr},
    {"calculate_all", calculate_all, METH_VARARGS, nullptr},
    {"calculate_all_json", calculate_all_json, METH_VARARGS, nullptr},
    {"require_coverage", require_coverage, METH_VARARGS, nullptr},
    {"orientation_model", orientation_model, METH_NOARGS, nullptr},
    {"require_calculation_coverage", require_calculation_coverage, METH_VARARGS, nullptr},
    {nullptr, nullptr, 0, nullptr}
};
PyModuleDef module = {PyModuleDef_HEAD_INIT, "_jpl_ephemeris", nullptr, -1, methods};
}

// Точка входа, имя определяется ABI CPython.
PyMODINIT_FUNC PyInit__jpl_ephemeris() { return PyModule_Create(&module); }

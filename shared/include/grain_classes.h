#ifndef GRAIN_CLASSES_H
#define GRAIN_CLASSES_H

typedef enum {
    GRAIN_CLASS_INTACT = 0,
    GRAIN_CLASS_DAMAGED = 1,
    GRAIN_CLASS_BROKEN = 2,
    GRAIN_CLASS_STONE = 3,
    GRAIN_CLASS_CHAFF = 4,
    GRAIN_CLASS_COUNT = 5
} GrainClass;

static inline const char *grain_class_name(int class_id)
{
    static const char *names[GRAIN_CLASS_COUNT] = {
        "intact_grain",
        "damaged_grain",
        "broken_grain",
        "stone",
        "chaff"
    };

    if (class_id < 0 || class_id >= GRAIN_CLASS_COUNT) {
        return "unknown";
    }

    return names[class_id];
}

#endif
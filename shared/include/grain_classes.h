#ifndef GRAIN_CLASSES_H
#define GRAIN_CLASSES_H

typedef enum {
    GRAIN_CLASS_INTACT = 0,
    GRAIN_CLASS_STAINED = 1,
    GRAIN_CLASS_BROKEN = 2,
    GRAIN_CLASS_CHALKY = 3,
    GRAIN_CLASS_COUNT = 4
} GrainClass;

static inline const char *grain_class_name(int class_id)
{
    static const char *names[GRAIN_CLASS_COUNT] = {
        "intact_grain", "stained_grain", "broken_grain", "chalky_grain"
    };
    if (class_id < 0 || class_id >= GRAIN_CLASS_COUNT) return "unknown";
    return names[class_id];
}
#endif

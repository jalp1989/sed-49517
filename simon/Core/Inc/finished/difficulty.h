#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    DIFFICULTY_EASY = 0,
    DIFFICULTY_MEDIUM,
    DIFFICULTY_HARD,
    DIFFICULTY_EXTREME
} DifficultyLevel;

void            Difficulty_Init(void);
void            Difficulty_Update(void);

uint16_t        Difficulty_GetRawValue(void);
DifficultyLevel Difficulty_GetLevel(void);
uint32_t        Difficulty_GetOnTimeMs(void);
uint32_t        Difficulty_GetOffTimeMs(void);

#endif /* DIFFICULTY_H */
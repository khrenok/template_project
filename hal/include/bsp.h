/**
 * @file bsp.h
 * @brief Общий (для всех таргетов) прототип входа BSP.
 *        src/ вызывает bsp_init() до любых обращений к периферии.
 */
#ifndef BSP_H
#define BSP_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Инициализация кристалла/платы (тактирование, обязательные клоки). */
void bsp_init(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_H */

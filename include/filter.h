/**
 * filter.h
 * 
 * Cabeçalho de funções para o algoritmo de fusão de leituras do IMU
 * GY-80 para o cálculo de ângulos.
 * 
 * Atualmente projetado somente para o monitoramento do Pitch. No futuro,
 * dadas as metas estendidas, talvez seja refeito para incluir o Yaw.
 * 
 * Autoria: Enrico Polez, Felipe Soares, Vitor Tomé
 */
#ifndef FILTER_H_
#define FILTER_H_

#include "gy80.h"

/**
 * @brief Atualiza o valor do Pitch com base nos dados do GY-80.
 * 
 * Essa função presume ser chamada em uma frequência determinística de 100Hz.
 * Se isso for violado, leituras serão prejudicadas.
 * 
 * @param packet Ponteiro para o pacote de dados do GY-80.
 */
void filter_update(const gy80_packet_t *packet);

/**
 * @brief Retorna o valor do ângulo de pitch atual.
 * 
 * Isso é feito dentro de um bloco atômico para a leitura não ser
 * corrompida por uma atualização simultânea.
 * 
 * @return Pitch.
 */
float filter_getAngle(void);

#endif /* FILTER_H_ */
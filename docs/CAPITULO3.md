# Capitulo 3 - O Padre
Fluxo: fim cap.2 (carta) -> `igreja_sub` (diario, nicho, carta de Eliseu, flashback) -> `mina` (entregar carta a viuva Helena; cutscene da morte) -> `igreja3` (revelacao do padre-demonio) -> `cemiterio` (cap.4).
Textos e cutscenes: `MeuJogo/scripts/Cap3.cpp` (slides: `S("Quem","fala","sprite")`, `N("narracao")`, `Cartao(...)`). Motor das cutscenes: `Cap3.hpp`.
Flags: cap3, cap3_intro, cap3_diario, cap3_carta, cap3_viuva, cap3_fim, cap4. Nomes (Anselmo, Helena) sao so texto: troque a vontade.
Luta do ocultista (mina): `Cap3Luta.cpp`. Solo = Aren (inimigo 40 HP); dupla = Aren+Mira em turnos (70 HP), sincronizada por netSend/netTake. Flag: cap3_luta.
Cutscenes no mapa (viuva na mina, padre na igreja): `Cap3Cena.cpp` + motor `Roteiro.hpp`. Sprites novos em assets: eliseu, helena_fantasma, viuva_caida, sangue_poca_1..4, gota, corte, faca, barreira.
Historia reescrita (cap. 3): lamparina na janela, o pao na marmita, o padre que mentiu "ele fugiu", o rosto que nunca erra nomes.

## Dutos dos ocultistas (novo)
Fluxo: igreja_sub (selos, runas, diario, carta) -> mina (luta, viuva morre, a rocha abre: `passagem_dutos`) -> **dutos** -> igreja3 (padre) -> cemiterio.
Cena `dutos`: `Cap3Dutos.cpp` (lore, brasas, alavancas cooperativas, portas, cutscenes) + `Cap3Duto.cpp` (3 duelos por turnos: ocultista_duto_1..3, o 3 e o Mestre do Circulo).
Flags: duto_ordem, duto_d1..d3, duto_brasas, duto_alav, duto_boss_eu, duto_fim_eu, cap3_passagem.

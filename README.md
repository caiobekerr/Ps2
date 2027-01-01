# Backrooms PS2 (simples) — AVISO: NÃO TESTADO EM PS2/PCSX2

Só o núcleo do jogo (core.c: labirinto, monstro, colisão, raycasting, HUD) foi testado no PC.
O código do PS2 (main_ps2.c, Makefile) foi escrito sem toolchain disponível: pode precisar de ajustes para compilar.

## Jogo
Labirinto amarelo. Ache 5 águas de amêndoa e a saída verde, fugindo da Entidade.
Controles: analógico esquerdo anda, direito gira (ou direcional), X / R1 corre, START reinicia.
Sem áudio.

## Compilar (Docker, no seu PC)
    docker run -it --rm -v "$PWD":/src -w /src ps2dev/ps2dev make
Gera BACKROOMS.ELF.

## Rodar
- PCSX2 (teste primeiro!): System > Run ELF > BACKROOMS.ELF
- OPL: copie BACKROOMS.ELF para a pasta APPS do dispositivo (USB/SMB/HDD) e crie um
  item no OPL Apps (o OPL executa .ELF direto em APPS). Não é necessário ISO.
- Se quiser mesmo ISO: use `mkisofs` com SYSTEM.CNF (BOOT2 = cdrom0:\BACKROOMS.ELF;1, VER = 1.00, VMODE = NTSC),
  e nomeie o ISO como SLUS_000.00.Backrooms.iso para OPL via USB.

## Teste no PC (lógica)
    gcc -O2 -o bkpc main_pc.c core.c -lm && ./bkpc 7
Escreve f0.ppm/f1.ppm (quadros) e verifica alcançabilidade.

## Riscos conhecidos
- Fila DMA do gsKit com muitos sprites (flush a cada 1200; ajuste se travar).
- Passo de tempo fixo 1/60 (em PAL/50Hz o jogo fica mais lento).
- Nomes da API libpad/gsKit podem variar entre versões do ps2dev.

## Só com celular (sem Docker)
1. Crie um repositório no GitHub (app ou site) e envie TODOS os arquivos desta pasta, incluindo `.github/workflows/build.yml`.
2. Aba Actions > build-ps2 > Run workflow. Ao terminar, baixe o artefato BACKROOMS-ELF.
3. Copie o ELF para o pendrive/HD do OPL (pasta APPS) ou teste num emulador de PS2 no celular.

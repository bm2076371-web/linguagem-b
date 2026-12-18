# Linguagem B (B-19 | B-20 PRO | B+ | B++ | B-SIG)

Uma família de linguagens de programação de altíssima velocidade, criptografia polimórfica e tempo real aeroespacial, criada por **Gleidson**.

## Arquitetura e Velocidade Real (ARM64)

| Versão | Arquitetura | Velocidade por Ciclo | Uso Principal |
| :--- | :--- | :--- | :--- |
| **B-19** | Máquina Virtual leve | ~5.195 ns | Protótipos rápidos e scripts |
| **B-20 PRO** | Bytecode Polimórfico + Senha | ~3.035 ns | Código fechado e proteção contra cópia |
| **B+** | Compilador Nativo ARM64 (AOT) | **10,3 ns** | Física pesada e simulações extremas |
| **B++** | Aeroespacial Determinístico | **10,9 ns** | Foguetes, pouso autônomo e missão crítica |
| **B-SIG** | Sinais Matemáticos Criptografados | **116 us** (total) | Escrita ofuscada (`ΩB-SIG-V1Ω`) |

## Instalação Rápida (Termux / Linux)

```bash
git clone https://github.com
cd linguagem-b
bash install.sh
```

## Comandos da Toolchain

```bash
b 19 arquivo.b                  # Executa na VM B-19
b 20-lock in.b out.b20 SENHA    # Criptografa com rotação de bits e senha
b 20-run out.b20 SENHA          # Executa binário protegido B-20 PRO
b plus in.b saida_arm64         # Compila nativo ARM64 (Velocidade Máxima)
b pp in.bpp saida_voo           # Compila com @realtime, require e ensure
b sig-lock in.b out.bsig CHAVE  # Converte para sinais matemáticos (.bsig)
b sig-run in.bsig CHAVE         # Decodifica sinais e roda no B+
```

## Exemplo: Pouso Autônomo (Suicide Burn) em B++

```b
@realtime 50000
let altitude = 1200.0
let velocidade = -95.0
let massa = 3890.0
let empuxo_max = 85000.0
let gravidade = 9.81
let dt = 0.001

require altitude > 0.0 && massa > 0.0
repeat 50000
    let accel_max = (empuxo_max / massa) - gravidade
    let dist_frenagem = (velocidade * velocidade) / (2.0 * accel_max)
    if velocidade < 0.0 && altitude <= (dist_frenagem * 1.03)
        let throttle = clamp_val(dist_frenagem / (altitude + 0.01), 0.0, 1.0)
    else
        let throttle = 0.0
    endif
    let velocidade = velocidade + (((throttle * empuxo_max) / massa - gravidade) * dt)
    let altitude = altitude + (velocidade * dt)
    if altitude <= 0.0
        let altitude = 0.0
        break
    endif
end
ensure altitude == 0.0 && velocidade > -3.0
print altitude
print velocidade
```

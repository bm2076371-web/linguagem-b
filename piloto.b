-- Piloto Automatico com corte de motor (MECO) na B-19
let altitude = 0.0
let velocidade = 0.0
let motor = 1.0
let dt = 0.05

repeat 200
    -- Se passar de 500 metros, corta o motor!
    if altitude >= 500.0 then
        let motor = 0.0
    endif

    let aceleracao = (motor * 22.0) - 9.81
    let velocidade = velocidade + (aceleracao * dt)
    let altitude = altitude + (velocidade * dt)
end

print altitude
print velocidade
print motor
print sqrt(2 * 9.81 * altitude)

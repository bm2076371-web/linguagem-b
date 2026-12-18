let altitude = 0.0
let velocidade = 0.0
let motor = 1.0
let dt = 0.0001

repeat 1000000
    if_ge altitude 500.0
        let motor = 0.0
    endif
    let empuxo = motor * 22.0
    let accel = empuxo - 9.81
    let velocidade = velocidade + (accel * dt)
    let altitude = altitude + (velocidade * dt)
end

print altitude
print velocidade
print motor

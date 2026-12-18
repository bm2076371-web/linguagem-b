let altitude = 0.0
let velocidade = 0.0
let motor = 1.0
let dt = 0.05

repeat 200
    if_ge altitude 500.0
        let motor = 0.0
    endif
    let empuxo = motor * 22.0
    let accel = empuxo - 9.81
    let dv = accel * dt
    let velocidade = velocidade + dv
    let ds = velocidade * dt
    let altitude = altitude + ds
end

print altitude
print velocidade
print motor

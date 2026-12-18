let altitude = 0.0
let velocidade = 0.0
let aceleracao = 15.0
let gravidade = 9.81
let dt = 0.1

repeat 100
    calc accel_real = aceleracao - gravidade
    calc dv = accel_real * dt
    calc velocidade = velocidade + dv
    calc ds = velocidade * dt
    calc altitude = altitude + ds
end

calc energia = 2.0 * gravidade
calc energia = energia * altitude
math vel_impacto = sqrt energia

print altitude
print velocidade
print vel_impacto

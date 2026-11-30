Estoy en el visor de animaciones

http://localhost:8272/anims
esrtoy revisando los datos de Ash (que es mi personaje favorito de este juego)

estoy sorprendido porque porfin puedo ver frame by frame como se mueven las cajas, lo cual me emociona bastante


act 0 es standing idle animation
act 1 es walk forward
act 2 es walk back
act 3 es taunt
act 4 es el acto de agacharse (desde standing)
act 5 es el crouch idle animation
act 7 vuelve a ser idle

act 11 es jump neutral
act 12 es jump forward?
act 13 es jump backwards
act 14, 15 y 16 es small jump ? (creo)
17,18 y 19 son otros tipos de jumps.

act 27 es un roll parece
act 28 es un backwards roll parece

act30 es run 

act35 es un backdash y parece que hereda mal algunas cajas

act 40 es blockstun estando de pie
act 42 es salir del blockstun estando de pie
act 43 es entrar a blockstun estando agachado

act 66 es tag out. harto startup!

hasta aquí parece que las cosas son más o menos universales, en el sentido que todos los personajes tienen estos acts en común.

estoy revisando el act 89 de Ash que es far A.

lo que si, es que veo que las cajas no están alineadas con el personaje, en el sentido de que la parte roja debería estar alineada con la mano que extiende Ash, por lo que debe haber alguna parte que no estamos tratando bien. en este sentido
en el frame 180 está alineado
frame 181 también, pero no veo que tenga frames heredados del anterior.
en el frame 182 está muy desalineado, ya que veo que el sprite está como medio centrado y como es más anchito por el ataque está un poco tirado para la izquierda pero las cajas las veo bien.
hay una caja verde de posición que quizás sea importante destacar que es la de posición. dejo una imagen de referencia en png dentro de /docs/Kofxi_ash_5A(f).png. debe ser la posición lo que faltaba alinear con el sprite.

en el act 90 que es crouch A, veo que el primer frame (196) tiene las cajas vulnerables perfectas
pero el frame 197 introduce una vulnerable sin mantener las otras, quizás hay algún parámetro mask o algo así interpretandose mal, ya que al menos debería haber mantenido una de las 2 cajas vulnerables del frame anterior
así mismo en el frame 198 solo muestra el activo y nuevamente está desalineado. 

en el act 91 (close B) los frames activos no heredan ninguna caja pero yo veo que en el juego si hereda al menos algunas , por lo que debe haber algo incorrecto ahí.. en el sentido ed que debe ser capaz de heredar algunas cajas y agregar otras.

el act 92 (far B) también pasa eso con los frames activos. debería heredar las del anterior. entonces me gustaría que agregaras más información de debug al respecto para ver los frames que heredan y que agregan a la vez.

act93 es crouch B

act94 es close C
act95 es far C
act96 es crouch C (que tiene 2 set de frames activos)

act97 es close D
act 98 es far D (aquí debe haber una equivocación en la heración de cajas, porque en el frame 265 que tiene 2 ticks sale como que heredó las cajas rojas lo cual no veo que sea cierto)
act99 es crouch D (y nuevamente heredó las cajas rojas lo cual no creo que sea cierto)
act 100 al 102  es jump A (y aquí está muy desalineado el personaje)
act 103 al 105 es jump B (con variantes)
act 106 al 108 es jump C (con variantes)
act 109 al act 111 es jump D (con variantes)

act 112 al 114 es small jump A (con variantes)
act 115 al 117 es small jump B (con variantes)
act 118 al 120 es small jump C (con variantes)
act 121 al 123 es small jump D (con vriantes)

act 124 al 126 son otro jump A (puede ser long jump, no estoy seguro pero si o si con variantes de left, neutral, right)
act 127 al 129 long jump B (con variantes)
act 130 al 132 long jump C (con variantes)
act 133 al 135 long jump D (con variantes)

despues empiezan a repetirse pero cambian varios fraames, estoy sorprendido por la cantidad de animaciones distintas para cosas que se ven iguales. sería ideal que pudieras explicarme las diferencias y qué referencias hay dentro del mismo archivo.. en una de esas en el UNI también viene la información de como marcar el movimiento especial?

act 160 es standing E. no se si saldrá también dentro de la información del archivo/ataque/animación si hace más daño que otros ataques. sería ideal revisarlo

act 161 al 166 variantes del jump E

act 171 es el recovery de un roll?


act 176 es la animación de un throw con C exitoso. en alguna de esas tiene que haber una cjaa de distinto calibre. relacionado a eso veo que se mueve una línea en la parte superior, no se que indicará pero me parece curioso.

act 184 es 6A ( command normal overhead). las cajas heredadas están fallando aquí.
act 185 ees 6A (command normal when cancelled into). es más rápido que el anterior (menos startup)

act 186 es 4B (command normal que avanza)
act 187 es 4D (command normal que retrocede)


act 188 emn adelante empiezan a definirse los specials. el primero es el proyectil debil [4],6+A
sería bueno que para los normales que son fácil de calcular tambien se calculara el startup.

act189 es [4],6+C. debiese tener cajitas de proyectiles en alguna parte y tambien vulnerables.


act190 es [2],8+B, es un ataque físico por lo cual funciona todo muy bien. 


act191 es [2],8+D. la versión que pega más fuerte del ataque anterior. tristemente no tiene invulnerabilidad en la patas :(


act 192 es el agarre de comando, 426+C. aquí no se muestra la caja de throw con otro color pero debería ser en el frame 10 (en el frame 329)

act 193 es el super thermidor (236236P) y tambien faltan cajas

act 194 es el super de patadas 236236K

act 195 es sans culottes, es un super donde se instala un fuego verde y queda ash con superpoderes que cambian varias propiedades. las cuales supongoq ue son las que se mencionan abajo (algunos movimientos cambian propiedades y deberian ser los siguientes acts)

act 196 es solo ash de pie. asumo que el recovery del sans culottes?

act 197 es la versión alternativa (dentro de sans culottes) del [4],6+A
act 198  es la versión alternativa (dentro de sans culottes) del [4],6+C

act 199 es la versión alternativa (dentro de sans culottes) del [2],8+B

act 200 es la versión alternativa (dentro de sans culottes) del [2],8+D (aquí puede que haya problemas de herencia de cajas ya que veo pocas vulnerables)

act 201 es el agarre de comando activado (cuando conecta). pareciera ser que tiene una versión alternativa cuando está en sans culottes

act 202 es el 6A overhead alternativo (en sans culottes es cancelable a especiales y a super)

act 203 es el 6A when cancelled into pero en sans culottes

act 204 es el 4B pero en sans culottes

act 205 es el 4D pero en sans culottes

act 206 es el 236236P pero en sans culottes

act207 es el 236236K pero en sans culottes

act 208 es el ultimo super que es 236236E solo en sans culottes.


por ejemplo para todos estos set ed animaciones, lo que venga antes de los activos se considera startup (contar la cantidad de frames)
los activos (los rojos) son activos (contar los frames, si es un set de activos juntos se pueden marcar 1+3)
y lo que venga después es recovery (contar todos los frames que no tengan rojos despues de ese ataque).

hay algunos ataques que tienen distintos sets de frames activos. ahí lo que se hace es usar una nomenclatura bien weona..

basicamente lo que se hace es mostrar con números normales los frames activos, luego con corchetes los que no son activos y luego con números normales los frames activos.

por ejemplo:
startup: 4F
activos: 2,[1],1,[10],1,[1]F
recovery: 39F

eso significa que hay varios gaps en el camino.



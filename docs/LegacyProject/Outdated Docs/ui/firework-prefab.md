# Firework Prefab

This is an explanation of what you need and what to do to use the existing firework prefab. 

## Preparation

1. To display the firework prefab you need the following packages: `Visual Effect Graph` and `Universal Render Pipeline`. Add them using the package manager: 
[step one](../resources/images/firework_prefab_1.png)
[step two](../resources/images/firework_prefab_2.png)
[step three](../resources/images/firework_prefab_3.png)
2. Create a `Render Pipeline` folder inside `Assets`. This step is optional, but should be done for consistency. 
[step four](../resources/images/firework_prefab_4.png)
3. Create an `Universal Render Pipeline` object as shown below:
[step five](../resources/images/firework_prefab_5.png)
Now there are the following objects shown inside the recently created folder `Render Pipeline`:
[step six](../resources/images/firework_prefab_6.png)
4. Go to project settings and select `Graphics`. Drag and drop the `URP` object into `Graphics`. 
[step seven](../resources/images/firework_prefab_7.png)
[step eight](../resources/images/firework_prefab_8.png)
5. After that the colors get pink, so you have to do the following to fix that: 
[step nine](../resources/images/firework_prefab_9.png)

## Usage

You can find the firework prefab in Unity inside of `Assets/Visual Effects`. If you want to use it, drag and drop it into the outline of the project (left upper corner in Unity, called *Hierarchie*).


:warning: Diese Anleitung der vorherigen Gruppe hat nicht funktioniert und wurde nicht umgesetzt, daher
folgend eine neue Anleitung was durchgeführt wurde für den Gewinner Screen

# Firework

## Rockets

![step one](../resources/images/FireworkDokuPic1.png)

The startcolor of Rocket 1 is blue, while by Rocket 2 red

![step two](../resources/images/FireworkDokuPic2.png)

Rate over Time by emission of Rocket 1 is 0.4, while by Rocket 2 it is 0.5

![step three](../resources/images/FireworkDokuPic3.png)

![step four](../resources/images/FireworkDokuPic4.png)

![step five](../resources/images/FireworkDokuPic5.png)

![step six](../resources/images/FireworkDokuPic6.png)


## Explosion particle

![step seven](../resources/images/fireworkExplosionParticle1.png)

The StartColor of explosion particle from Rocket 2 is red

The Rate over Time by Emission is 50

Count under Burst is 65

![step eight](../resources/images/fireworkExplosionParticle2.png)

The Color of Trail of the explosion particle from Rocket 2 is Gradient red to orange

## Sparks 

![step nine](../resources/images/FireworkDokuPic7.png)



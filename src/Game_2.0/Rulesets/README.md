# Rulesets Documentation

The rulesets contain game mode relevant events/flags. 

## BaseRuleset.gd

This script acts as a parent class for all other ruleset scripts. 

- `ruleset : Dictionairy`  
  This is dictionary stores a event_flag-value pair. The event should be something that may happen in the game that is relevant for the coresponding game mode for example the white ball hast to be the first ball to be hit (white_first). The value should always be either true or false.

- `func clear() -> void`  
  This function should reset the event_flags, mostly to false. This function is not implemented in the parent class and has to be implemented in every child class.

## EightBallRuleset.gd

This script serves as a container for the Eight Ball rules. 

- `func ready() -> void`  
  This function initializes the ruleset dictionary with all neccessary event_flags for the game mode when you create a instance of this script.

- `func clear() -> void`  
  This function sets all event_flags to false.

## NineBallRuleset.gd

This script serves as a container for the Nine Ball rules. 

- `func ready() -> void`  
  This function initializes the ruleset dictionary with all neccessary event_flags for the game mode when you create a instance of this script.

- `func clear() -> void`  
  This function sets all event_flags to false.

## RotationRuleset.gd

This script serves as a container for the Rotation rules. 

- `func ready() -> void`  
  This function initializes the ruleset dictionary with all neccessary event_flags for the game mode when you create a instance of this script.

- `func clear() -> void`  
  This function sets all event_flags to false.
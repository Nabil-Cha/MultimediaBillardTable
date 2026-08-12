# Billiard Component

- [Billiard tsx](../../../src/Frontend/src/components/Billiard/Billiard.tsx)

The code is a React component that renders a billiards game using the Matter.js physics engine. The component takes in props such as the dimensions of the game area, the position and color of balls, and a cue for striking the balls. The component also has a state for rendering pocket events, which are circles that appear when a ball goes into a pocket.

The component uses the **useRef hook** to create references for the DOM elements for the box and canvas. It also uses the useMemo hook to create a memoized version of the game markers and primary color.

The component uses the **useEffect hook** to setup the physics engine and render the game on the canvas. It creates borders, balls, game markers, and pocket events. It also runs the engine and render.

The component also uses another useEffect to animate pocket events, by updating the state with the new events props.
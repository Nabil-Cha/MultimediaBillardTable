# Views

- [Game tsx](../../../src/Frontend/src/views/Game/Game.tsx)
- [Main tsx](../../../src/Frontend/src/views/Main/Main.tsx)
- [StartMenu tsx](../../../src/Frontend/src/views/StartMenu/StartMenu.tsx)

#### Game.tsx
The code in the Game folder defines a React functional component called "Game" that renders a "Billiard" component. The "Game" component uses the Hooks API to manage the state of the game.

The "dimensions" constant is set to an object with a width and height property and is passed as a prop to the "Billiard" component. It also uses useMemo hook to memoize the value and prevent unnecessary re-renders.

**It also defines three state variables:**

"balls" which is an array of "IBilliardBall" objects that represents the positions of the balls in the game.
"events" which is an array of "IBilliardEvent" objects that represents events that occur in the game, such as a ball being pocketed.
"cue" which is an "IBilliardCue" object that represents the cue in the game.
It also uses "useEffect" hook to handle side effects, like connecting to a web socket server. It creates two different web socket connections, one for the game state and another for the events. It also sets the "isGameRunning" state variable when the socket connection is established and it sets it back to false when the connection is disconnected.

When the game state message is received, it parse the data and pass it to the "formatSocketGameMessage" utility function that formats the data to the expected format. This message updates the "balls" state variable.

When the game events message is received, it parse the data and pass it to the "formatSocketEventsMessage" utility function that formats the data to the expected format. This message updates the "events" state variable.

Finally, the component returns JSX that renders the "Billiard" component, passing it the dimensions, balls, events, cue and a flag "showGameMarkers" to determine whether to show the game markers or not.

#### Main.tsx
The code in the Main folder defines a React component called "Main" that renders different views based on the current URL path. It's using the react-router-dom library, which provides a set of components for handling client-side routing in a React application.

The component is using the Routes component, which is the top-level component for handling client-side routing. Inside Routes component, there are multiple Route component.

The first Route component has a path set to AppRoute.Default. This route will match the URL path /, so when the user navigates to the root of the application, the StartMenu component will be rendered.

The second Route component has a path set to AppRoute.Game. This route will match the URL path /game, so when the user navigates to /game path, the Game component will be rendered.

The third Route component has a path set to *, which is a wildcard character that will match any path that doesn't match any of the previous routes. This route is used to handle any unknown routes that the user navigates to, and it will redirect the user to the default route.

So, in summary, this code defines a Main component that uses React Router to handle client-side routing in the application, and it renders different views based on the current URL path. When the user navigates to the root of the application, it will render the StartMenu component. When the user navigates to the /game path, it will render the Game component. And for any unknown routes, it will redirect the user to the default route.

#### StartMenu.tsx
The code in the StartMenue folder is a React functional component called StartMenu that renders the start menu of a virtual billiard table application. It makes use of several components from the @fluentui/react library such as DefaultButton, IconButton, PrimaryButton, Stack, StackItem, and Text. It also uses the Link component from the react-router-dom library to navigate to the game view.

The component is wrapped in a div with the class 'startMenuContainer'. The div contains a 'panel' div which is further divided into two parts - 'panelHeader' and 'panelBody'.

The 'panelHeader' div contains a Stack component that is horizontally aligned and has a horizontal gap of 15px between the children. It has two children, a StackItem containing the logo of the application, and another StackItem containing an IconButton with an icon of 'Settings'.

The 'panelBody' div contains another Stack component that is vertically aligned with a vertical gap of 15px between children. This stack has two children, a StackItem containing a description about the application, and another StackItem containing another Stack component, that is horizontally aligned and has a horizontal gap of 15px between children. This inner stack has two children, both of them are StackItem's containing a Link component that navigates to the AppRoute.Game route when clicked. The first StackItem contains a PrimaryButton with text 'Spiel starten' and the second StackItem contains a DefaultButton with text 'Modus wählen'.

Overall, the component renders a start menu with a header containing the logo and settings button, and a body containing a description, and two buttons to navigate to the game view. The class 'startMenuContainer' and 'panel' are custom classes that are used to style the menu.
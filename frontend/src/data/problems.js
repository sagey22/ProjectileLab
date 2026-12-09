// Problems that are fully set up. Each one lists:
//   mode     which values the student is given (the C++ backend decides how to solve it)
//   fields   the editable inputs, with their starting values in "defaults"
//   find     the quantities the backend should find and explain
//   asks     what the problem asks for, in plain words
//
// "summary" and "asks" are written in our own words. If you want the book's full
// wording on the page, paste it into the "bookText" field of the problem.
// "level" follows the dots in the book (one dot = Beginner, two = Intermediate,
// three = Advanced); change it here if you disagree.

// Every input the problems use. "short" is the label used when naming a run.
const catalog = {
  v0: { label: 'Initial speed', symbol: 'v_0', unit: 'm/s', decimals: 1, short: 'v₀' },
  angle: { label: 'Launch angle', symbol: '\\theta', unit: '°', decimals: 1, short: 'θ' },
  h0: { label: 'Initial height', symbol: 'y_0', unit: 'm', decimals: 1, short: 'y₀' },
  g: { label: 'Gravitational acceleration', symbol: 'g', unit: 'm/s²', decimals: 2, short: 'g' },
  vx: { label: 'Horizontal velocity component', symbol: 'v_x', unit: 'm/s', decimals: 1, short: 'vₓ' },
  vy0: { label: 'Initial vertical velocity component', symbol: 'v_{0y}', unit: 'm/s', decimals: 1, short: 'v₀ᵧ' },
  T: { label: 'Time', symbol: 'T', unit: 's', decimals: 2, short: 'T' },
  X: { label: 'Horizontal distance', symbol: 'X', unit: 'm', decimals: 2, short: 'X' },
  hStart: { label: 'Height of the starting point', symbol: 'y_{\\text{start}}', unit: 'm', decimals: 1, short: 'y_start' },
  hEnd: { label: 'Height of the landing point', symbol: 'y_{\\text{end}}', unit: 'm', decimals: 1, short: 'y_end' },
  H: { label: 'Maximum height', symbol: 'H', unit: 'm', decimals: 3, short: 'H' },
  yTarget: { label: 'Target height', symbol: 'y', unit: 'm', decimals: 1, short: 'y' },
  xTarget: { label: 'Horizontal distance', symbol: 'x', unit: 'm', decimals: 1, short: 'x' },
  ratio: { label: 'Range ratio (Planet X ÷ earth)', symbol: 'D_X/D', unit: '', decimals: 2, short: 'ratio' },
  gRatio: { label: 'Gravity ratio (Mars ÷ earth)', symbol: 'g_{\\text{Mars}}/g_{\\text{earth}}', unit: '', decimals: 3, short: 'g ratio' },
  balloonSpeed: { label: 'Speed of the descending balloon', symbol: 'v_b', unit: 'm/s', decimals: 1, short: 'v_b' },
  vRel: { label: 'Speed of the stone relative to the basket', symbol: 'v_{\\text{rel}}', unit: 'm/s', decimals: 1, short: 'v_rel' },
  L: { label: 'Length of the incline', symbol: 'L', unit: 'm', decimals: 1, short: 'L' },
  a: { label: 'Acceleration along the incline', symbol: 'a', unit: 'm/s²', decimals: 2, short: 'a' },
  alpha: { label: 'Incline angle', symbol: '\\alpha', unit: '°', decimals: 1, short: 'α' },
  Rmax: { label: 'Greatest distance from the explosion', symbol: 'R_{\\max}', unit: 'm', decimals: 1, short: 'R' },
}

// Builds the list of input fields for a problem: catalog entry plus any overrides.
function fields(...specs) {
  return specs.map((spec) => {
    const [key, override] = Array.isArray(spec) ? spec : [spec, {}]
    return { key, ...catalog[key], ...override }
  })
}

const allProblems = [
  {
    code: '3.9',
    title: 'Book Sliding Off a Table',
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'flightTime',
    summary:
      'A physics book slides off the edge of a horizontal tabletop at a known speed and takes a known time to reach the floor. Find the height of the table and where the book lands, then its velocity just before impact.',
    note: 'The graph-drawing part of the book problem is replaced by the interactive plot.',
    fields: fields('v0', ['angle', { decimals: 1 }], ['T', { label: 'Time in the air', decimals: 3 }], 'g'),
    defaults: { v0: 1.1, angle: 0, T: 0.35, g: 9.8 },
    asks: [
      'Height of the tabletop above the floor',
      "Horizontal distance from the table's edge to where the book lands",
      'Horizontal and vertical velocity components, speed, and direction just before it reaches the floor',
    ],
    find: ['launchHeight', 'range', 'vx', 'finalVy', 'finalSpeed', 'finalAngle'],
  },
  {
    code: '3.10',
    title: 'Diver and the Ledge',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'horizontalSpeed',
    summary:
      'A swimmer runs off the top of a cliff and leaps horizontally. A narrow ledge sticks out at the bottom. Find the least speed she needs when leaving the top so that she lands beyond the ledge.',
    note: "The swimmer's weight is given in the book but is not needed.",
    fields: fields(
      ['hStart', { label: 'Height of the starting point', decimals: 2 }],
      'hEnd',
      ['X', { decimals: 2 }],
      'g',
    ),
    defaults: { hStart: 9.0, hEnd: 0, X: 1.75, g: 9.8 },
    asks: ['Minimum horizontal speed at the top of the cliff so that she just misses the ledge'],
    find: ['launchSpeed'],
  },
  {
    code: '3.11',
    title: 'Two Crickets and a Cliff',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'flightTime',
    summary:
      'Two crickets jump from the top of a cliff. One simply drops and takes a known time to reach the ground. The other jumps horizontally at a known speed. Find how far from the base of the cliff the second one lands.',
    note: 'Both crickets start with no vertical velocity, so they are in the air for the same time. The book gives the speed as 95.0 cm/s; it is entered here as 0.950 m/s.',
    fields: fields(['v0', { decimals: 3 }], 'angle', ['T', { label: 'Time in the air', decimals: 2 }], 'g'),
    defaults: { v0: 0.95, angle: 0, T: 3.5, g: 9.8 },
    asks: ['Horizontal distance from the base of the cliff to where the second cricket lands'],
    find: ['range'],
  },
  {
    code: '3.12',
    title: "Quarterback's Pass",
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'components',
    summary:
      'A football is thrown with known horizontal and upward velocity components. Find the time to reach the highest point, how high that is, how long the ball is in the air, and how far it travels horizontally.',
    note: 'Compare the total time in the air with the time to the highest point. The graph-drawing part of the book problem is replaced by the interactive plot.',
    fields: fields('vx', 'vy0', 'h0', 'g'),
    defaults: { vx: 20.0, vy0: 12.0, h0: 0, g: 9.8 },
    asks: [
      'Time to reach the highest point',
      'Height of that point above the throw',
      'Time for the ball to return to its original level',
      'Horizontal distance traveled in that time',
    ],
    find: ['timeToMaxHeight', 'riseAboveLaunch', 'timeOfFlight', 'range'],
  },
  {
    code: '3.13',
    title: 'Leaping the River',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'horizontalSpeed',
    summary:
      'A car finds the bridge washed out and tries to jump the river. The road where it takes off is higher than the far bank. Find the speed it needs to just clear the river and its speed when it lands.',
    note: '',
    fields: fields(
      ['hStart', { label: 'Height of the starting point' }],
      ['hEnd', { label: 'Height of the landing point' }],
      ['X', { decimals: 1 }],
      'g',
    ),
    defaults: { hStart: 21.3, hEnd: 1.8, X: 61.0, g: 9.8 },
    asks: ['Speed at takeoff needed to just clear the river', 'Speed just before landing on the far side'],
    find: ['launchSpeed', 'finalSpeed'],
  },
  {
    code: '3.14',
    title: "The Froghopper's Record Jump",
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'maxHeightAngle',
    summary:
      'A froghopper leaps at a known angle and reaches a known maximum height above level ground. Find its takeoff speed and the horizontal distance it covers.',
    note: 'The height is entered in meters (58.7 cm = 0.587 m).',
    fields: fields(['H', { decimals: 3 }], 'angle', 'g'),
    defaults: { H: 0.587, angle: 58.0, g: 9.8 },
    asks: ['Takeoff speed of the leap', 'Horizontal distance covered by the leap'],
    find: ['launchSpeed', 'range'],
  },
  {
    code: '3.15',
    title: 'A Ball Rolling Off a Table on Planet X',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'rangeRatio',
    summary:
      'A ball rolls off a table inside a starship on earth and lands a certain distance from the foot of the table. On Planet X, with the same table and the same speed, it lands 2.76 times as far. Find the acceleration due to gravity on Planet X.',
    note:
      'The answer does not depend on the speed or table height. They are only used to draw the two paths so you can compare them. The exact value is 1.286 m/s², which rounds to 1.29.',
    fields: fields(
      ['ratio', { decimals: 2 }],
      ['g', { label: 'Gravity on earth' }],
      ['v0', { label: 'Speed off the table (for the graph only)' }],
      ['hStart', { label: 'Table height (for the graph only)' }],
    ),
    defaults: { ratio: 2.76, g: 9.8, v0: 3.0, hStart: 1.5 },
    asks: ['Acceleration due to gravity on Planet X'],
    find: ['gPlanet'],
  },
  {
    code: '3.20',
    title: 'Dart and Monkey',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'monkeyDart',
    summary:
      'A dart gun is aimed straight at a monkey hanging in a tree. The monkey lets go at the instant the dart is fired. Find where the dart and monkey meet for different dart speeds, and what happens if the dart is too slow.',
    note:
      'Try the three speeds from the book: 12.0, 8.0 and 4.0 m/s. At 4.0 m/s the dart and the monkey both reach the ground before they meet.',
    fields: fields(
      ['v0', { label: 'Initial speed of the dart' }],
      ['angle', { label: 'Departure angle' }],
      ['X', { label: 'Horizontal distance to the monkey', decimals: 2 }],
      'g',
    ),
    defaults: { v0: 12.0, angle: 42.0, X: 3.0, g: 9.8 },
    asks: [
      'Initial height of the monkey above the gun',
      'Time for the dart to reach the monkey',
      'Height above the ground where they meet (or whether they meet at all)',
    ],
    find: ['monkeyHeight', 'timeToMonkey', 'meetHeight'],
  },
  {
    code: '3.23',
    title: 'Stone Thrown From a Descending Balloon',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'balloonStone',
    summary:
      'A balloon descends at a steady speed. A person in its basket throws a stone sideways, perpendicular to the balloon\'s path, and it hits the ground a known time later. Find how high the balloon was, how high it is when the stone lands, how far the stone is from the basket, and the stone\'s velocity as seen from the basket and from the ground.',
    note:
      'The masses in the book problem are not needed. The horizontal velocity is the same for the person in the basket and for someone on the ground; only the vertical velocity differs.',
    fields: fields(
      'balloonSpeed',
      'vRel',
      ['T', { label: 'Time the stone is in the air' }],
      'g',
    ),
    defaults: { balloonSpeed: 20.0, vRel: 15.0, T: 6.0, g: 9.8 },
    asks: [
      'Height of the balloon when the stone is thrown',
      'Height of the balloon when the stone hits the ground',
      'Distance from the stone to the basket at the instant it lands',
      'Horizontal and vertical velocity components just before landing, as seen from the basket and from the ground',
    ],
    find: ['launchHeight', 'balloonHeightAtHit', 'distanceFromBasket', 'vx', 'vyInBasketFrame', 'finalVy'],
  },
  {
    code: '3.47',
    title: 'Test Rocket on an Incline',
    level: 'Advanced',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'inclineLaunch',
    summary:
      'A test rocket speeds up from rest along a sloping ramp. At the instant it leaves the top of the ramp the engines shut off and it moves only under gravity. Find the greatest height it reaches above the ground and how far from the bottom of the ramp (point A) it lands.',
    note: 'Point A is at ground level at the bottom of the incline.',
    fields: fields('L', 'a', 'alpha', 'g'),
    defaults: { L: 200.0, a: 1.25, alpha: 35.0, g: 9.8 },
    asks: [
      'Maximum height above the ground that the rocket reaches',
      'Greatest horizontal distance of the rocket beyond point A',
    ],
    find: ['maxHeight', 'distanceFromA'],
  },
  {
    code: '3.48',
    title: 'Martian Long Jump',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'gravityScaling',
    summary:
      'An athlete does a long jump on earth, spending a certain time in the air, reaching a certain height, and covering a certain distance. If she jumps in exactly the same way on Mars, where gravity is weaker, how do these three quantities compare with their earth values?',
    note:
      'The answer does not depend on the jump itself. The speed and angle are only used to draw both jumps on the graph.',
    fields: fields(
      ['gRatio', { label: 'Gravity ratio (Mars ÷ earth)' }],
      ['g', { label: 'Gravity on earth' }],
      ['v0', { label: 'Jump speed (for the graph only)' }],
      ['angle', { label: 'Takeoff angle (for the graph only)' }],
    ),
    defaults: { gRatio: 0.379, g: 9.8, v0: 8.0, angle: 30.0 },
    asks: ['Time in the air on Mars', 'Maximum height on Mars', 'Horizontal distance on Mars'],
    find: ['timeRatio', 'heightRatio', 'distanceRatio'],
  },
  {
    code: '3.49',
    title: 'Dynamite!',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'maxRangeSpeed',
    summary:
      'A demolition crew blows an old building apart with dynamite. Debris flies off in all directions and is found as far as a certain distance from the explosion. Estimate the greatest speed at which the debris was thrown outward.',
    note:
      'Assumptions: no air resistance, the debris starts at ground level, and the farthest pieces were thrown at 45°, the angle that gives the greatest range.',
    fields: fields('Rmax', 'g'),
    defaults: { Rmax: 50.0, g: 9.8 },
    asks: ['Maximum speed at which the debris was blown outward'],
    find: ['launchSpeed'],
  },
  {
    code: '3.16',
    title: 'Shell Fired From Level Ground',
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'launch',
    summary:
      'A shell is fired from level ground at a given speed and angle. Find the components of its initial velocity, the time to reach its highest point, its maximum height, and how far from the firing point it lands.',
    note: 'The last part of the book problem (acceleration and velocity at the highest point) is not included yet.',
    fields: fields('v0', 'angle', 'h0', 'g'),
    defaults: { v0: 50.0, angle: 60.0, h0: 0, g: 9.8 },
    asks: [
      'Horizontal and vertical components of the initial velocity',
      'Time to reach the highest point',
      'Maximum height above the ground',
      'Horizontal distance traveled before landing',
    ],
    find: ['vx', 'vy0', 'timeToMaxHeight', 'maxHeight', 'range'],
  },
  {
    code: '3.17',
    title: 'Baseball Passing a Height Twice',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'launch',
    summary:
      'A baseball leaves the bat at a known speed and angle. It passes through a certain height once on the way up and once on the way down. Find both times, the velocity components at each, and the velocity when it returns to bat level.',
    note: 'The landing level is the launch level (initial height 0).',
    fields: fields('v0', 'angle', 'h0', 'g', ['yTarget', { label: 'Target height' }]),
    defaults: { v0: 30.0, angle: 36.9, h0: 0, g: 9.8, yTarget: 10.0 },
    asks: [
      'The two times at which the ball is at the target height',
      'Horizontal and vertical velocity components at each of those times',
      'Speed and direction when the ball returns to the level it left the bat',
    ],
    find: ['timeAtHeightUp', 'timeAtHeightDown', 'vx', 'vyAtHeightUp', 'vyAtHeightDown', 'finalSpeed', 'finalAngle'],
  },
  {
    code: '3.18',
    title: 'Shot Put Release',
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'flightTime',
    summary:
      'A shot putter releases the shot above the ground at a known speed and angle, and it lands a known time later. Find the velocity components at the start and end, how far it was thrown, and how high above the ground it was released.',
    note: 'The acceleration part, the question about the range formula, and the graphs are not included; the plot replaces the graphs.',
    fields: fields('v0', 'angle', ['T', { label: 'Time in the air' }], 'g'),
    defaults: { v0: 12.0, angle: 51.0, T: 2.08, g: 9.8 },
    asks: [
      'Velocity components at the beginning and end of the flight',
      'Horizontal distance the shot was thrown',
      'Height above the ground when it was released',
    ],
    find: ['vx', 'vy0', 'finalVy', 'range', 'launchHeight'],
  },
  {
    code: '3.19',
    title: 'Win the Prize',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'launch',
    summary:
      'A quarter is tossed at a known speed and angle and lands in a dish on a shelf a known horizontal distance away. Find the height of the shelf above the hand and the vertical velocity of the coin just before it lands in the dish.',
    note: 'The graph continues down to the launch level; the coin actually lands in the dish at the height found.',
    fields: fields('v0', 'angle', 'h0', 'g', ['xTarget', { label: 'Horizontal distance' }]),
    defaults: { v0: 6.4, angle: 60.0, h0: 0, g: 9.8, xTarget: 2.1 },
    asks: ['Height of the shelf above the point where the quarter leaves the hand', 'Vertical component of the quarter\'s velocity just before it lands'],
    find: ['heightAtX', 'vyAtX'],
  },
  {
    code: '3.21',
    title: 'Rock Thrown From a Roof',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'launch',
    summary:
      'A person on the roof of a building throws a rock at a given speed and angle above the horizontal. Find how high the rock rises above the roof, how fast it is moving just before it hits the ground, and how far from the base of the building it lands.',
    note: 'The graph-sketching part of the book problem is replaced by the interactive plot.',
    fields: fields('v0', 'angle', 'h0', 'g'),
    defaults: { v0: 30.0, angle: 33.0, h0: 15.0, g: 9.8 },
    asks: [
      'Maximum height of the rock above the roof',
      'Speed of the rock just before it hits the ground',
      'Horizontal distance from the base of the building to the landing point',
    ],
    find: ['riseAboveLaunch', 'finalSpeed', 'range'],
  },
  {
    code: '3.22',
    title: 'Firehose Stream',
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    mode: 'angleFromDistanceTime',
    summary:
      'Firefighters aim a hose at a burning building a known distance away. The water leaves the hose at a known speed and takes a known time to reach the building. Find the angle of the hose, the speed and acceleration of the water at its highest point, and the height and speed where it hits the building.',
    note: 'The end of the hose is at ground level.',
    fields: fields('v0', ['X', { label: 'Horizontal distance' }], ['T', { label: 'Time to reach the target' }], 'g'),
    defaults: { v0: 25.0, X: 45.0, T: 3.0, g: 9.8 },
    asks: [
      'Angle of elevation of the hose',
      'Speed and acceleration of the water at the highest point of its path',
      'Height above the ground where the water strikes the building, and its speed just before it hits',
    ],
    find: ['launchAngle', 'speedAtPeak', 'accelAtPeak', 'heightAtT', 'speedAtT'],
  },
]

// Keep the list in textbook order (3.9, 3.10, ... 3.49).
export const readyProblems = allProblems.sort(
  (a, b) => parseFloat(a.code.split('.')[1]) - parseFloat(b.code.split('.')[1]),
)
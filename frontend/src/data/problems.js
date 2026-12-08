// Problems that are fully set up. Each one lists the editable inputs (with their
// starting values) and which quantities the backend should find and explain.
//
// "summary" is a short description in our own words. If you want the book's full
// wording on the page, paste it into the "bookText" field of the problem.

// The four launch inputs shared by every projectile problem.
export const projectileFields = [
  { key: 'v0', label: 'Initial speed', symbol: 'v_0', unit: 'm/s', decimals: 1 },
  { key: 'angle', label: 'Launch angle', symbol: '\\theta', unit: '°', decimals: 1 },
  { key: 'h0', label: 'Initial height', symbol: 'y_0', unit: 'm', decimals: 1 },
  { key: 'g', label: 'Gravitational acceleration', symbol: 'g', unit: 'm/s²', decimals: 2 },
]

export const readyProblems = [
  {
    code: '3.16',
    title: 'Shell Fired From Level Ground',
    level: 'Beginner',
    category: 'Projectile motion',
    type: 'projectile',
    summary:
      'A shell is fired from level ground at a given speed and angle. Find the components of its initial velocity, the time to reach its highest point, its maximum height, and how far from the firing point it lands.',
    bookText: '',
    note:
      'The last part of the book problem (acceleration and velocity at the highest point) is not included yet.',
    defaults: { v0: 50.0, angle: 60.0, h0: 0.0, g: 9.8 },
    asks: [
      'Horizontal and vertical components of the initial velocity',
      'Time to reach the highest point',
      'Maximum height above the ground',
      'Horizontal distance traveled before landing',
    ],
    find: ['vx', 'vy0', 'timeToMaxHeight', 'maxHeight', 'range'],
  },
  {
    code: '3.21',
    title: 'Rock Thrown From a Roof',
    level: 'Intermediate',
    category: 'Projectile motion',
    type: 'projectile',
    summary:
      'A person on the roof of a building throws a rock at a given speed and angle above the horizontal. Find how high the rock rises above the roof, how fast it is moving just before it hits the ground, and how far from the base of the building it lands.',
    bookText: '',
    note: 'The graph-sketching part of the book problem is replaced by the interactive plot.',
    defaults: { v0: 30.0, angle: 33.0, h0: 15.0, g: 9.8 },
    asks: [
      'Maximum height of the rock above the roof',
      'Speed of the rock just before it hits the ground',
      'Horizontal distance from the base of the building to the landing point',
    ],
    find: ['riseAboveLaunch', 'finalSpeed', 'range'],
  },
]
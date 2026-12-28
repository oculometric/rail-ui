// woah, look at this, a custom text file format!
// let's re-create the existing UI shall we?

Button [<0p, 0p>, <50%, 100p>, TOP_CENTER, TOP_CENTER] b0(text: "add a new button");

Widget [<0p, 0p>, <20c, 8c>, MIDDLE_RIGHT, TOP_RIGHT] panel()
{
    Button [<0p, 0p>, <20c, 2c>] b3();
    Button [<0p, 2c>, <20c, 2c>](); // originally b4
    Button [<0p, 4c>, <20c, 2c>]() // originally b5
    {
        Button [<0p, 1c>, <10c, 2c>](); // originally b6
        Button [<10c, 1c>, <10c, 2c>](); // originally b7
    };
};
Button [<0, 0>, <50%, 10c>, BOTTOM_CENTER, BOTTOM_CENTER](); // originally b2

// originally 'l'
Label [<0,0>, <100,100>](verticalAlign: 0, text: "Hello, World!");

Label [<2c, 4c>, <30c, 20c>] (
    text: "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:',.<>/?\|~`1234567890",
    wrap: 1, italic: 1);

/* 
 * damn, that was easy!
 * i should really test this a lot more though
 */

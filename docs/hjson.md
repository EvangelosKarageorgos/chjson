## JSON Hierarchy ##

We define a hierarchy of JSON definitions.
* Strict JSON (***JSON***): JSON as defined in RFC 8259
* Relaxed JSON (***RJSON***): Strict JSON with more relaxed rules
* Extended JSON (***EJSON***: Relaxed JSON with an additional data type
* Compositional JSON (***CJSON***): Extended JSON with rules for combining values
The library supports all these JSON parsing modes. The input text ***must*** be in utf-8 encoding.

## Relaxed JSON - RJSON ##

Relaxed JSON is strict JSON with more relaxed rules to make it more human-friendly.

#### Comments: ####
```
The input stream can have both multi-line and single-line comments between the tokens.
A JSON string or number or any other token can't get interrupted by a comment.
The rule is that comments are treated exactly like whitespace.
Single-line comments start with // and go on until the end of the line (character 10 or 13)
Multi-line comments start with /* and end with */ .
For both types of comments, the rule is that when the comment begins, it will go on until the first
encounter of its terminating character sequence. This means that nested comments of the same type are not allowed.
For example:
  for the line
    /* comment */ */
  the comment will end at the */ sequence right after the word "comment". The next */ sequence will be an error.
  for the line
    /* // [nl]  */
  where [nl] is a new line character, the comments are fine since there is no conflict of the character sequence types
  for the line
    /* outer /* inner */ */
  the comment will start at the bagining, and it will end on the first encounter of */ right after the "inner" word. The next */ sequence will be an error
```

#### Trailing commas: ####
```
Both the objects and the lists can have a trailing comma after the last element/property.
For example, both [1, 2,] and {"a": 1, "b": 2,} are valid.
The limit is only one trailing comma, not multiple or multiple commas between elements/properties.
Also, empty dictionaries and lists still can't have commas in them.
For example, [,] [1,,2] {,} {"a":1,,"b":2} are still invalid
```

#### Single-quoted strings: ####
```
All JSON strings, dna object keys can be defined both as usual double-quoted strings as well as single-quoted strings.
Single-quoted strings start and end with the ' character. The rules for single-quoted strings are the same as for the double-quoted strings.
The one difference is that the character ' must be escaped inside them using the backslash / .
For example: "hello", "a\"b", "it's", 'hello', 'a"b', 'it\'s' are all valid.
```
	
#### Object keys as identifiers: ####
```
For JSON objects, the property key can be defined as a double-quoted string, a single-quoted string, or an identifier.
Identifiers are character sequences that start with a lower case or uppercase English letter or an underscore _.
After the first character, every other character can have the same letters and underscore, as well as digits 0 to 9.
For example:
  {"a":5}, {'a':5}, {a:5}, {_id5:5} are all valid.
  {5id:5}, {id-a:5} are invalid
```

#### Number type definitions are relaxed: ####
```
You can have leading zeros before the integer part of the number.
For example, 01, 00, 03.6 are valid
You can ommit digits before or after the decimal point
For example, .5 5. 5.e10 are all valid
You can have leading + symbol
For example, -5 +5 are valid
```

#### Hex number type: ####
```
you can define a positive integer as a hex number as 0x plus the digits of appropriate letters.
Both lower case and upper case latters a-f and A-F are allowed.
For example:
  0x00, 0xAB, 0xab, 0xaB, 0x123456789A are valid
  +0x01, -0x01, 0X01, 0x01.5 are invalid
```

## Extended JSON - EJSON ##

Extended JSON is relaxed JSON plus a new value type, the extension type.
This is a user-defined type that has application-specific interpretation.

```
An extension value starts with ${ and ends with }
No whitespace (or comments) is allowed between the $ sign and the { character.
Within the curly braces, there is a strict sequence of allowed characters that can't be interrupted by whitespace or comments.
The value can't be empty between the curly braces.
The allowed characters are:
  English lower case or upper case letters a-z or A-Z
  Numerical digits 0-9
  Characters ! # % & * + , - . / : ; < = > ? @ [ ] ( ) ^ _ ` | ~
  Any other character is invalid
  For example:
    ${5} , ${14a&} , ${ab-cd-} , ${key=`value`} are valid
    $ , ${} , $ {5} , ${a b} , ${ab"c"} , ${/* */5} are invalid
```

## Compositional JSON (CJSON) ##

Compositional JSON is extended JSON plus special symbols that dictate how JSON values can be combined.
This model expects a JSON value hierarchy, where you have an initial JSON value,
and you can define a new JSON value that inherits from the original, adding, removing, overriding and replacing values.
This hierarchy is represented as a series of two-element combinations, where the
initial value is the left hand side (LHS), and the new value is the right hand
side (RHS). Therefore, the representation is LHS -> RHS, where the properties of the combination
are represented by special symbols in the RHS value.

The LHS is always a value, while the RHS is either a value, or symbols plus a value, or just symbols.

When combining, we consider elements or values from the LHS or the RHS:
```
value : specifically a JSON value
element: either a dictionary property or a JSON value
```

Categories of the symbols:
```
combination operator (OP) - specifies how a LHS element is combined with a RHS element
  @ : override - indicates that only the RHS element is to be considered
  & : merge - indicates that the LHS element and RHS element are to be merged together
  ^ : insert - indicates that the RHS element is to be inserted into the LHS element
modifer symbol (MOD) - changes the behavior of combination operators or the roles of LHS and RHS elements
  ! : delete - indicates that an element from the LHS is excluded from the result
  ~ : reverse - indicates that the LHS element and RHS element switch roles for the combination
```

Placement of symbols:
```
in place of a value V, you can have:
  V       : just the value
  OP V    : a combination operator and the value
  OP ~    : a combination operator and the stand-alone reverse symbol
  ~  V    : the reverse symbol and the value
  ~  OP V : the reverse symbol, a combination operator and the value
  ~       : the stand-alone reverse symbol
  !       : the delete symbol
```

The effects of these symbols is different when they are alone, or when they pair up with values, depending on the context:
```
Stand-alone symbols:
  ~ : use the LHS element
  ! : delete the LHS element
Symbol plus value:
  @: use the RHS element
  &: merge the LHS element with the RHS element
  ^: insert the RHS element into the LHS element
```
The effect of the stand-alone symbols depends on what context they appear in, meaning what is the parent value of the LHS element:
```
dict:
  The stand-alone symbols may only appear in place of property values and affect that particular property.
    ! : the resulting dict will not have that LHS property
    ~ : the resulting dict will definately have that LHS property
list:
  ! : the resulting list will not contain that LHS value
  ~ : the resulting list will contain that LHS value
```

However, when a combination symbol is paired with a RHS value, this results in a combination of the LHS value and the RHS value.
The form of this combination is dictated by the combination symbol, and if there is no combination symbol, a default merge (&) symbol is assumed.
If there is an additional ~ symbol before the combination symbol, this indicates that the LHS value and RHS value will switch roles when combined.
Thus, the following cases are defined:
```
LHS: LHS_value, RHS: RHS_value       ->  LHS_value & RHS_value
LHS: LHS_value, RHS: ~RHS_value      ->  RHS_value & LHS_value
LHS: LHS_value, RHS: OP RHS_value    ->  LHS_value OP RHS_value
LHS: LHS_value, RHS: ~OP RHS_value   ->  RHS_value OP LHS_value
```

Given the operation LHS_value OP RHS_value, the combination of two elements, depending on the combination operator, is defined as such:
```
If the LHS_value and RHS_value are different types of values, or if they are of the same type, but they aren't dicts or lists:
  LHS_value @ RHS_value  ->  RHS_value
  LHS_value & RHS_value  ->  RHS_value
  LHS_value ^ RHS_value  ->  RHS_value
If both LHS_value and RHS_value are dicts:
  LHS_dict @ RHS_dict  ->  RHS_dict
  LHS_dict & RHS_dict  ->  dict with union of properties of both LHS_dict and RHS_dict. Properties that overlap will be combined.
  LHS_dict ^ RHS_dict  ->  dict with all properties of LHS_dict, plus the properties of RHS_dict that don't exist in the LHS_dict.
If both LHS_value and RHS_value are lists:
  LHS_list @ RHS_list  ->  RHS_list
  LHS_list & RHS_list  ->  list with number of elements max(length(LHS_list), length(RHS_list)). Values that overlap will be combined.
  LHS_list ^ RHS_list  ->  concatenates the contents of both lists. The resulting list will have all values of LHS_list, and then all values of RHS_list.
```

Represenative examples:

Difference between override, merge and insert on dicts:
```
{p1: L1, p2: L2, p3: L3} @ {p1: R1, p2:  R2, p4: R4} = {p1:  R1  , p2:  R2  , p4: R4}
{p1: L1, p2: L2, p3: L3} & {p1: R1, p2:  R2, p4: R4} = {p1: L1&R1, p2: L1&R2, p3: L3, p4: R4}
{p1: L1, p2: L2, p3: L3} ^ {p1: R1, p2:  R2, p4: R4} = {p1:  L1  , p2:  L2  , p3: L3, p4: R4}
```

Difference between override, merge and insert on lists:
```
[L1, L2, L3] @ [ R1,  R2]       = [ R1  ,  R2]
[L1, L2]     @ [ R1,  R2, R3]   = [ R1  ,  R2  , R3]
[L1, L2, L3] & [ R1,  R2]       = [L1&R1, L2&R2, L3]
[L1, L2]     & [ R1,  R2, R3]   = [L1&R1, L2&R2, R3]
[L1, L2, L3] ^ [ R1,  R2]       = [ L1  ,  L2  , L3,  R1,  R2]
[L1, L2]     ^ [ R1,  R2, R3]   = [ L1  ,  L2  , R1,  R2,  R3]
```

The delete symbol on dict property values exclude that property from the result:
```
{p1: L1, p2: L2, p3: L3} @  {p1: R1, p2: !, p4: R4} = {p1:  R1  , p4:  R4}
{p1: L1, p2: L2, p3: L3} &  {p1: R1, p2: !, p4: R4} = {p1: L1&R1, p3:  L3  , p4: R4}
{p1: L1, p2: L2, p3: L3} &  {p1: R1, p2:R2, p4: !}  = {p1: L1&R1, p2: L2&R2, p3: L3}
{p1: L1, p2: L2, p3: L3} ^  {p1: R1, p2: !, p4: R4} = {p1:  L1  , p3:  L3  , p4: R4}
{p1: L1, p2: L2, p3: L3} ^  {p1: R1, p2:R2, p4: !}  = {p1:  L1  , p2:  L2  , p3: L3}
```

The delete symbol on lists:
```
[L1, L2, L3] @ [R1, !]      = [R1]
[L1, L2, L3] @ [! , R2]     = [R2]
[L1, L2, L3] & [R1, !]      = [L1&R1, L3]
[L1, L2]     & [R1, R2, !]  = [L1&R1, L2&R2]
[L1, L2]     & [R1, ! , R3] = [L1&R1, R3]
[L1, L2, L3] ^ [R1, !]      = [L1   , L2,   L3,   R1]
[L1, L2, L3] ^ [! , R2]     = [L1   , L2,   R2]
[L1, L2]     ^ [R1, R2, !]  = [L1   , L2,   R1,   R2]
[L1]         ^ [! , ! , R1] = [R1]
```

The reverse symbol on dicts:
```
Stand-alone ~ copies the property value on the other dict, while ~ paired with a value swaps the values across the two dicts.
{p1: L1, p2: L2, p3: L3}  @ {p1: R1, p2: ~ , p4: R4} = {p1:  R1  , p2:  L2  , p4:  R4}
{p1: L1, p2: L2, p3: L3} ~@ {p1: R1, p2: ~ , p4: R4} = {p1:  L1  , p2:  L2  , p3:  L3}
{p1: L1, p2: L2, p3: L3}  & {p1: R1, p2: ~ , p4: R4} = {p1: L1&R1, p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~& {p1: R1, p2: ~ , p4: R4} = {p1: R1&L1, p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3}  & {p1: R1, p2:~R2, p4: R4} = {p1: L1&R1, p2: R2&L2, p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~& {p1: R1, p2:~R2, p4: R4} = {p1: R1&L1, p2: L2&R2, p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3}  & {p1: R1, p2: R2, p4:~R4} = {p1: L1&R1, p2: L2&R2, p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~& {p1: R1, p2: R2, p4:~R4} = {p1: R1&L1, p2: R2&L2, p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3}  ^ {p1: R1, p2: ~ , p4: R4} = {p1:  L1  , p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~^ {p1: R1, p2: ~ , p4: R4} = {p1:  R1  , p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3}  ^ {p1: R1, p2:~R2, p4: R4} = {p1:  L1  , p2:  R2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~^ {p1: R1, p2:~R2, p4: R4} = {p1:  R1  , p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3}  ^ {p1: R1, p2: R2, p4:~R4} = {p1:  L1  , p2:  L2  , p3:  L3, p4:  R4}
{p1: L1, p2: L2, p3: L3} ~^ {p1: R1, p2: R2, p4:~R4} = {p1:  R1  , p2:  R2  , p3:  L3, p4:  R4}
```

The reverse symbol on lists:
```
Stand-alone ~ copies the list element on the other list, while ~ paired with a value, swaps the values across the two lists.
[L1, L2, L3]  @ [ R1,  R2]       = [ R1  ,  R2]
[L1, L2, L3]  @ [ R1,  ~]        = [ R1  ,  L2]
[L1, L2, L3] ~@ [ R1,  ~]        = [ L1  ,  L2  , L3]
[L1, L2]      @ [ R1, ~R2, R3]   = [ R1  ,  L2  , R3]
[L1, L2]     ~@ [ R1, ~R2, R3]   = [ L1  ,  R2  , R3]
[L1, L2, L3]  & [ R1, ~R2]       = [L1&R1, R2&L2, L3]
[L1, L2, L3] ~& [ R1, ~R2]       = [R1&L1, L2&R2, L3]
[L1, L2, L3]  & [ R1,  ~]        = [L1&R1,  L2  , L3]
[L1, L2, L3] ~& [ R1,  ~]        = [R1&L1,  L2  , L3]
[L1, L2]      & [ R1,  R2, R3]   = [L1&R1, L2&R2, R3]
[L1, L2]     ~& [ R1,  R2, R3]   = [R1&L1, R2&L2, R3]
[L1, L2, L3]  ^ [ R1,  R2]       = [ L1  ,  L2  , L3, R1, R2]
[L1, L2, L3]  ^ [ R1,  ~]        = [ L1  ,  L2  , L3, R1, L2]
[L1, L2, L3] ~^ [ R1,  ~]        = [ R1  ,  L2  , L1, L2, L3]
[L1, L2, L3]  ^ [ R1, ~R2]       = [ L1  ,  R2  , L3, R1, L2]
[L1, L2, L3] ~^ [ R1, ~R2]       = [ R1  ,  L2  , L1, R2, L3]
```

Reverse and delete symbols on dicts:
```
the delete symbol is always assumed to be on the RHS, even when using the reverse operator
{p1: L1, p2: L2, p3: L3}  @ {p1: R1, p2:  ! , p4: R4} = {p1:  R1  , p4: R4}
{p1: L1, p2: L2, p3: L3} ~@ {p1: R1, p2:  ! , p4: R4} = {p1:  L1  , p2: L2 , p3: L3}
{p1: L1, p2: L2, p3: L3}  & {p1: R1, p2:  ! , p4: R4} = {p1: L1&R1, p3: L3 , p4: R4}
{p1: L1, p2: L2, p3: L3} ~& {p1: R1, p2:  ! , p4: R4} = {p1: R1&L1, p3: L3 , p4: R4}
{p1: L1, p2: L2, p3: L3}  ^ {p1: R1, p2:  ! , p4: R4} = {p1:  L1  , p3: L3 , p4: R4}
{p1: L1, p2: L2, p3: L3} ~^ {p1: R1, p2:  ! , p4: R4} = {p1:  R1  , p3: L3 , p4: R4}
```

Reverse and delete symbols on lists:
```
The delete symbol can be transferred over to the LHS list if a reverse operator is applied
[L1, L2, L3]  @ [ R1,  !]        = [ R1]
[L1, L2, L3] ~@ [ R1,  !]        = [ L1  ,  L3]
[L1, L2, L3]  & [ R1,  !]        = [L1&R1,  L3]
[L1, L2, L3] ~& [ R1,  !]        = [R1&L1,  L3]
[L1, L2, L3]  ^ [R1, !]          = [L1   , L2,   L3,   R1]
[L1, L2, L3] ~^ [R1, !]          = [R1   , L2,   L3]
[L1, L2, L3]  ^ [! , R2]         = [L1   , L2,   R2]
[L1, L2, L3] ~^ [! , R2]         = [R2   , L1,   L2,   L3]
```



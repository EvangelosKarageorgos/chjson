### Compositional Tree Building Language (CTBL) ###

The ***Compositional Tree Building Language***, or ***CTBL***, is a JSON-based language that can define a tree (or forest) of nodes with properties.
Parsing and processing a CTBL stream ultimately produces a tree of objects that have structured properties.
Elements, element definitions, and the complicated mechanisms that CTBL provides are utilities that facilitate the construction and management of such a tree.

```
Element:
  An element is a node on the tree.
  It can have properties, defined as a CJSON object, as well as a unique identifer for it, and searchable keywords to facilitate searching for similar elements on the tree.
Element Definition:
  A blueprint for elements. It has its own properties and entire subtree of descendant elements.
  It doesn't exist in the tree, but it can serve as a template for constructing elements.
  As a simple programming analogy, an element definition is like a class and the element is like an instance of this class.
```

When defining an element, you define a set of properties and a list of sub-elements that will be that element's children on the tree.
You can also define a list of keywords, called the element's index, that facilitate searching for that element or elements like it on the tree.
Finally, you can specify a unique identifier that specifically refers to that element.

In order to facilitate defining complicated elements, you can specify a list of element definitions to inherit their properties, indexes and children.
The final set of properties, index and children that this element will have is a combination of the properties, children and index of the element definitions it inherits from, and the ones you have defined.
The rules of how these properties, index and children combine will be specified in detail.

Every element definition has its own name that elements can refer to in order to inherit from it.

An element can be defined by its tag, optional properties and optional children elements.

The general syntax of an element is as such:
```
  ELEMENT_TAG PROPERTIES CHILDREN
```

ELEMENT_TAG specifies the element definition(s) that this element inherits from, as well as its unique ID and index keywords.
PROPERTIES is an optional JSON dictionary that defines the properties of that element
CHILDREN is an optional clause that defines the child elements of that element

An element can be defined as just the ELEMENT_TAG, ELEMENT_TAG plus PROPERTIES, ELEMENT_TAG plus CHILDREN, or ELEMENT_TAG plus PROPERTIES plus CHILDREN.
An element definition has almost the same general syntactic structure, ELEMENT_DEFINITION_TAG [PROPERTIES] [CHILDREN].

Elements that are defined as descendants of an element definition have a slightly different syntax than those that are defined as part of the tree.
For elements that are defined on the tree:

The ELEMENT_TAG is structured as such:
```
  [ID | INHERITS ? INDEX]
```
It's enclosed in single brackets [ ].

All three parts, ID, INHERITS and INDEX are optional, but they have this specific order when present.

Since those parts are all optional, the element tag has these forms:
```
  [] - none of the parts are specified
  [ID|] - only the ID part is specified
  [INHERITS] - only the INHERITS part is specified
  [?INDEX] - only the INDEX part is specified
  [ID|INHERITS] - only the ID and INHERITS parts are specified
  [ID|?INDEX] - only the ID and INDEX parts are specified
  [INHERITS?INDEX] - only the INHERITS and INDEX parts are specified
  [ID|INHERITS?INDEX] - all three parts are specified
```

The ID part is a single identifier that has one or more characters that are allowed (see allowed identifier characters). The identifier must me unique across the entire tree.
The INHERITS part is an colon-seperated sequence of identifiers that represent element definition names, specifying the element definitions it inherits from.
The INDEX part is a whitespace-seperated list of generic keywords (that follow the identifier allowed character rules) that can be used to search for that element or elements like it in the tree.

Example:
```
  [myelement|foo:bar?find me] - an element, identified uniquely as 'myelement', that inherits from the 'foo' and 'bar' element definitions, and also defines the keywords 'find' and 'me' to facilitate searching for it.
```

Elements that are defined as descendants of an element definition can't have an ID part, since they aren't guaranteed to be instantiated only once, but they can have an additional part, a PLACEHOLDER part:
Those elements are structured like this:
```
  [PLACEHOLDER INHERITS ? INDEX]
```
Since there is no ID part, the vertical bar | character isn't allowed.
The PLACEHOLDER part is optional and will be explained at a later point.

An element definition also has the structure ELEMENT_DEFINITION_TAG [PROPERTIES] [CHILDREN].
The difference is that there can be placeholders among its descendant elements, the role of which will be explained later.

The ELEMENT_DEFINITION_TAG is structured as such:
```
  [[INHERITS INDEX]]
```
It doesn't have a PLACEHOLDER part or an ID part.
It is enclosed in double brackets [[ ]] that can't be seperated by comments or whitespace.
The INHERITS part is mandatory, and its last identifier is that element definition's name.

Example:
```
  [[bar:baz ? find me]] - an element definition with the name 'baz' that inherits from 'bar'.
  Any element that inherits from 'baz' will inherit properties and other attributes from 'bar' and from this element definition.
  It will also inherit the 'find' and 'me' index keywords.
```

The PROPERTIES part of an element or element definition is a CJSON object (a dictionary)

The CHILDREN part of an element or element definition is defined as a sequential list of elements, element definitions, and stand-alone placeholders enclosed in parentheses.

An element can be fully defined in-place, or it can draw upon element definitions to obtain default properties, children and index that it can override.

Example:
```
  [[handle?all-handles]] {color:'black'}
  [[box]] {width:5, height: 5} ( [handle] )
  [box] {width: 10} (
    [[fb|box:fancybox]] {color:'red'}
    [box] [fancybox]
  )
```

In this case, the tree will consist of the root node that has width=10 and height=5.

The root node will have three child nodes, one with color='black', one with width=5 and height=5, and one with width=5, height=5 and color='red'.

Those two last child nodes will have a single child with color='black'.

You can locate the fancybox element directly by using its id, 'fb'.

Also, you can search the tree for elements with the index keyword 'all-handles' and locate all three handle elements.

#### Inheritance: ####

The sequence of element names on an INHERITS part in both an element and an element definition dictate the sequence of inheritance, from left to right.
For example, an element [FIRST : SECOND : THIRD] will be constructed as such:
	The attributes from the element definion 'FIRST' will combine with those of 'SECOND', and the resulting definition will then combine with THIRD.
	Finally, the resulting definition will combine with the locally-defined properties, children and index of the element instance.

In terms of defining how two elements or element definitions combine, we designate a left-hand-side element definition as LHS and a right-hand-side element definition or instance as RHS.
The properties of two combining definitions will be merged using CJSON rules, with the first definition being the LHS and the second definition being the RHS, and they will combine using the merge operator.
The index of both definitions will be combined in a set that contains all index keywords from both of them.
Without the use of placeholders, the resulting node will have the children of the LHS element plus the children of the RHS element.

#### Placeholders: ####

Placeholders specify how the children of a LHS element definition and the children of a RHS element combine to produce the children of the resulting element.
We will refer to the LHS element's children as LHS elements and to the RHS element's children as RHS elements.
We will also refer to the resulting element's children as the result.
In the absence of any placeholder, the result will be the LHS elements and RHS elements concatenated.
Placeholders are directives that can appear on an element definition's child elements insige their tags, or stand-alone among the element definition's children.
The result will be the LHS elements combined with the RHS elements as the placeholders dictate.
Any LHS element that doesn't have a placeholder in its tag will be included as it is.

A placeholder takes the RHS elements as input and produces a list of elements to be added to the resulting element's children as the output.
The directives inside a placeholder can specify a RHS element, a range of RHS elements, or all RHS elements, whether they will be included in the output or not, and whether to reverse their order.
It is enclosed in < and > and it consists of positive or negative integer numbers, the ! symbol, the ? symbol, the ~ symbol and the : symbol.

You can specify RHS elements as a single number, or a range R1:R2, where R is either an element's position (referred to here as an element index) or a question mark.
A RHS element index can be positive, with index=1 refering to the first element, or negative, with -1 refering to the last.
An index can't be 0, -0 or start with 0 or -0.

```
N - the Nth RHS element
N1:N2 - all elements from the N1'th to the N2'th.
N:? - all elements from the Nth element to the last element
?:N - all elements from the first element to the Nth
```

Ranges are inclusive, meaning that both ends of the specified range will be considered.


A placeholder can be in any of these forms:
```
  <N> - the Nth RHS element will be included to the result
  <~N> - the Nth RHS element from the end will be included to the result
  <R1:R2> - the range of RHS elements from the R1'th to the R2'th will be inserted to the result.
  <~R1:R2> - reverse input - the RHS elements will be reversed before interpreting where R1 and R2 refer to, and will stay in reverse order when they are inserted to the result.
  <R1:R2~> - reverse output - R1 and R2 will refer to the RHS elements in their original order, but the selected elements will be in reverse order when they get inserted to the result.
  <~R1:R2~> - reverse input and output - the selected RHS elements will maintain their original order in the result, but R1 and R2 will refer to them as if they were in reverse order.
  <!N> - the Nth RHS element will not be inserted by default.
  <!R1:R2> - the range of RHS elements from the R1'th to the R2'th will not be inserted by default.
  <!~N> - the Nth RHS element (refered to in reverse order) will not be inserted by default.
  <!~R1:R2> - the range of RHS elements (refered to in reverse order) from the R1'th to the R2'th will not be inserted by default.
  <> - all RHS elements that weren't referenced in any other placeholder will be inserted here.
  <~> - all RHS elements that weren't referenced in any other placeholder will be inserted here, but in reverse order.
  <!> - any RHS elements that weren't referenced by any placeholder will not be inserted to the result.
```

The placeholder forms that contain the exclusion symbol (!) are called exclusive placeholders, while all other forms are called inclusive.

Exclusive placeholders can only be stand-alone and their position among the LHS elements is irrelevant.

Inclusive placeholders specify that the elements they refer to are inserted at the site of the placeholder.

If an inclusive placeholder is part of a LHS element's tag, the RHS elements it refers to will be combined with that LHS element.

A RHS element can be instantiated multiple times if it's referenced by multiple placeholders.

RHS elements that have a specified ID must be instantiated and they can be instantiated only once.

Placeholders are part of the element definition that specified them. If there are more element definitions among that element definition's descendants, they can have their own placeholders.
Let's look at an example. We want to use placeholders to specify a template for a page that has a header, a footer and the main content.
One that uses the template must instantiate a page element, and the first child will be the header, the second child will be the footer, and all other children are the main content.
Also, the following element definitions already exist:

```
[[text]] {align: 'flow'}
[[label]] {align: 'center'}
[[header]] {background_color:'light-grey'}
[[footer]] {background_color:'grey'}
[[content]] {background_color:'light-green'}
```

#### Example 1: simple element reordering ####
```
  [[page]] (
    <1>
    <>
    <2>
  }
	
  [page](
    [header:label] {text:'The header', font_size:32}
    [footer:label] {text:'The footer', font_size:20}
    [content:text] {text:'content 1', font_size:10}
    [content:text] {text:'content 2', font_size:10}
    [content:text] {text:'content 3', font_size:10}
    [content:text] {text:'content 4', font_size:10}
  )
```
Result:
```
  [] (
    [] {text:'The header', background_color:'light-grey', align:'center', font_size:32}
    [] {text:'content 1', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 2', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 3', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 4', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'The footer', background_color:'grey', align:'center', font_size:20}
  )
```

#### Example 2: placeholder in tags to modify elements ####
```
  [[page]] (
    [<1>header:label] {font_size:32}
    [<>content:text] {font_size:10}
    [<2>footer:label] {font_size:20}
  }
  
  [page](
    [] {text:'The header'}
    [] {text:'The footer'}
    [] {text:'content 1'}
    [] {text:'content 2'}
    [] {text:'content 3'}
    [] {text:'content 4'}
  )
```

Result:
```
  [](
    [] {text:'The header', background_color:'light-grey', align:'center', font_size:32}
    [] {text:'content 1', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 2', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 3', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'content 4', background_color:'light-green', align:'flow', font_size:10}
    [] {text:'The footer', background_color:'grey', align:'center', font_size:20}
  )
```

#### Example 3: placeholders in non-children descendants of the element definition ####
```
  [[page]] (
    [header] (
      [<1>label] {font_size:32, color:'red'}
    )
    [content] (
      [<>text] {font_size:10, color:'green'}
    )
    [footer] (
      [<2>label] {font_size:20, color:'blue'}
    )
  )
  
  [page](
    [] {text:'The header'}
    [] {text:'The footer'}
    [] {text:'content 1'}
    [] {text:'content 2'}
    [] {text:'content 3'}
    [] {text:'content 4'}
  )
```

Result:
```
  [](
    [] {background_color:'light-grey'} (
      [] {text:'The header', align:'center', font_size:32, color:'red'}
    )
    [] {background_color:'light-green'} (
      [] {text:'content 1', align:'flow', font_size:10, color:'green'}
      [] {text:'content 2', align:'flow', font_size:10, color:'green'}
      [] {text:'content 3', align:'flow', font_size:10, color:'green'}
      [] {text:'content 4', align:'flow', font_size:10, color:'green'}
    )
    [] {background_color:'grey'} (
      [] {text:'The footer', align:'center', font_size:20}
    )
  )
```

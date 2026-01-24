
# Overview

The first step here is to write a JSON parser that will convert valid json into a usable in memory object

# What is a JSON?

object defined by a set of curly braces
within an object there can be multiple members
    how do we differentiate different members?
        there will be a comma in between the different members
    when parsing, how do we know that we have run out of members to parse through, and thus, can exist this object level?
        if the next character is a closing brace, then we are out of members and can move up to to the next object level

what data types are supported for the values?
    strings, numbers, objects, boolean, null, arrays
only strings are allowed for the values

# High level design

## Lexer


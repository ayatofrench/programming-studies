package main

import "core:fmt"
import "core:os"

main :: proc() {
  fmt.println("Number of command-line args:", len(os.args))
  for arg, i in os.args {
    fmt.println("Arg #", i, arg)
  }

  if len(os.args) > 1 {
    os.remove(os.args[1])
  }
}

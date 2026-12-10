; RUN: %opt -load-pass-plugin %plugin -passes=pallas-rv -disable-output "%s"

define i32 @main() {
    ret i32 0
}

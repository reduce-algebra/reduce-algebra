# GNU Emacs REDUCE Integrated Development Environment #

## Major modes for editing and running REDUCE source code ##

### [Francis Wright](https://sites.google.com/site/fjwcentaur) ###

Version 1.15, December 2026

REDUCE IDE is a package that provides an Integrated Development Environment for the [REDUCE computer algebra system](https://reduce-algebra.sourceforge.io/) within the GNU Emacs editor.  Its two major components are Emacs Lisp libraries that provide major modes for editing REDUCE source code and running a *command-line version* of REDUCE in an Emacs window.  It assumes that Emacs is running under a GUI such as Microsoft Windows or the X Window System, and displays Unicode character sets correctly.  REDUCE IDE does not include REDUCE, which is available separately from [SourceForge](https://sourceforge.net/projects/reduce-algebra/).  You don't need to install REDUCE in order to edit REDUCE source code using REDUCE IDE, but if you want to run REDUCE in REDUCE IDE then you do need to install REDUCE.

REDUCE IDE now requires GNU Emacs version 30 or later and I support only Microsoft Windows and Linux.

## Installation ##

I recommend that you install the latest complete package, which includes the manual in Info format, by following the instructions on the [REDUCE IDE home page](https://reduce-algebra.sourceforge.io/reduce-ide/).  Alternatively, you can download a package file (see [*Repositories and Releases*](#repositories-and-releases) below) to any convenient directory and run the Emacs command `package-install-file` on it.  For further details, see [*Packages* in the Emacs manual](https://www.gnu.org/software/emacs/manual/html_node/emacs/Packages.html).

## Documentation ##

The REDUCE IDE manual should be available as an Info document in Emacs once you have installed the REDUCE IDE package.  It is also available as a PDF document and a multi-page HTML document via the [REDUCE IDE home page](https://reduce-algebra.sourceforge.io/reduce-ide/).

You can also generate the manual yourself in various formats, including `info`, `HTML` and `PDF`, from `reduce-ide.texinfo`, but you need the [GNU Texinfo package](https://www.gnu.org/software/texinfo/).  The commands I use to generate the formats that I provide are listed at the end of the file `reduce-ide.texinfo`.  For further details, please see sections 20 to 22 of the [Texinfo manual](https://www.gnu.org/software/texinfo/manual/texinfo/) or this [quick summary](https://en.wikipedia.org/wiki/Texinfo).

## Repositories and Releases ##

The primary repository is [GitHub](https://github.com/fjwright/REDUCE-IDE).  The main source files (only, see below) for release versions are also available from [SourceForge](https://sourceforge.net/p/reduce-algebra/code/HEAD/tree/trunk/generic/emacs/).  Releases as Emacs package (`.tar`) files are available from [GitHub](https://github.com/fjwright/REDUCE-IDE/releases) and in a more convenient form that is recognised by the Emacs package manager via the [REDUCE IDE home page](https://reduce-algebra.sourceforge.io/reduce-ide/).

## Main Source Files ##

Required:

* `reduce-mode.el`  &ndash;  REDUCE source code editing mode

Optional:

* `reduce-font-lock.el`  &ndash;  support syntactic highlighting
* `reduce-delim.el`  &ndash;  highlight matching group or block delimiters
* `reduce-run.el`  &ndash;  run REDUCE in an Emacs buffer
* `reduce-extra.el`  &ndash;  experimental optional extra functionality
* `reduce-dired.el`  &ndash;  run a file in REDUCE from a dired buffer
* `reduce-ide.texinfo`  &ndash;  texinfo manual

## To Do ##

* Support listproc like procedure.
* Check relation between standard and REDUCE mode key bindings.
* Check switch-to-reduce and related commands.
* Resolve REDUCE Run mode fontification clash with Comint mode.
* On Microsoft Windows, make REDUCE interruptible.
* Version 2 (maybe): use treesitter for parsing.
* Make double-click select a group or block, as for brackets.

## Main Updates since REDUCE IDE 1.14 ##

* Revise `reduce-etags-regexps` default value to avoid spurious tags.
* Bind `<return>` as well as `RET` in `reduce-run-mode-map`, and bind `C-<return>` and `C-RET` to plain `newline` to produce multi-line input without sending intermediate lines to REDUCE.
* Define new faces `reduce-error`, `reduce-warning` and `reduce-trace` to highlight errors, warnings and tracing in REDUCE Run mode.  The faces `reduce-warning` and `reduce-trace` inherit from the faces `warning` and `success` respectively.  Correct highlighting of tracing in CSL REDUCE and add highlighting of tracing in PSL REDUCE.  (This probably needs further revision.)
* New file `reduce-dired.el`; load it to provide commands in a Dired buffer to run the current file as a REDUCE program.  This is best automated by including `(with-eval-after-load 'dired (require 'reduce-dired))` in your .emacs file.
* Wait for a REDUCE prompt in increments of 0.1s instead of 1s.
* Define a new face `reduce-header`, which inherits from the face `bold`.  Use it to format the REDUCE header distinctively.  Also, make it read-only and throw a user error (instead of entering it as new input) if you type RET with point in the header.
* New mode, REDUCE View mode, which is just REDUCE major mode plus View minor mode, used by default for `.rlg` files.
* Revise completion and abbrev support in both Edit and Run modes to work better and use standard Emacs facilities.
  * Move non-completions into a new shared abbrevs table and enable abbrev-mode by default; to turn it off, customize `reduce-mode-hook` and/or `reduce-run-mode-hook` to remove `abbrev-mode`.
  * **Incompatible change:** Replace `reduce-completion-alist` with `reduce-completion-list`, since completions are now just strings.
* Improve `reduce-insert-block` and `reduce-insert-group`.
* Remove the facility to load just the Run mode menu into REDUCE mode, which didn't really work; either load all or none of `reduce-run`.  Hence, all non-nil values of `reduce-run-autoload` are now equivalent.

<!-- Local Variables: -->
<!-- fill-column: 1000 -->
<!-- eval: (auto-fill-mode -1) -->
<!-- eval: (visual-line-mode 1) -->
<!-- eval: (visual-wrap-prefix-mode 1) -->
<!-- End: -->

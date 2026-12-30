\ convert.fs: conversions in whole numbers
: feet>inches ( feet -- inches )  12 * ;
: inches>cm ( inches -- cm )  254 * 100 / ;
: feet>cm ( feet -- cm )  feet>inches inches>cm ;

# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
"""A setuptools based setup module.

See:
https://packaging.python.org/en/latest/distributing.html
https://github.com/pypa/sampleproject
"""

# Always prefer setuptools over distutils
from setuptools import setup, find_packages
# To use a consistent encoding
from codecs import open
from os import path

here = path.abspath(path.dirname(__file__))

# Get the long description from the README file
with open(path.join(here, 'README.md'), encoding='utf-8') as f:
    long_description = f.read()

setup(
    name='stasdr',
    version='1.0.0',
    description='Python bindings for the STA SDK (STA-SDR)',
    long_description=long_description,
    url='https://searchingthinair.web.app/sdr/docs',
    author='Searching Thin Air Ltd.',
    author_email='hello@searchingthinair.com',
    license='MIT',
    python_requires='>=3',
    classifiers=[
        'Development Status :: 5 - Production/Stable',
        'Intended Audience :: End Users/Desktop',
        'Intended Audience :: Science/Research',
        'Intended Audience :: Telecommunications Industry',
        'Topic :: Communications :: Ham Radio',
        'Topic :: Scientific/Engineering',
        'Topic :: Software Development :: Libraries :: Python Modules',
        'License :: OSI Approved :: MIT License',
        'Programming Language :: Python :: 3',
    ],
    keywords='sta-sdr sdr radio',
    packages=find_packages(exclude=['contrib', 'docs', 'tests']),
    install_requires=['cffi'],
)
